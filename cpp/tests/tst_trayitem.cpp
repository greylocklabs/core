#include "greylock/Identity.h"
#include "greylock/Tray.h"

#include <QCoreApplication>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusReply>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace greylock;
using namespace Qt::StringLiterals;

namespace {

/// The panel's side: takes the entries offered to it.
class FakeWatcher : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")

public:
    QStringList offered;

public Q_SLOTS:
    Q_SCRIPTABLE void RegisterStatusNotifierItem(const QString &service) { offered << service; }
};

} // namespace

class TestTrayItem : public QObject
{
    Q_OBJECT

    /// A logo for hosts without the app's icon, as when it runs from a build.
    QTemporaryDir m_dir;
    QString m_logo;

private Q_SLOTS:
    void initTestCase()
    {
        m_logo = m_dir.filePath(u"logo.png"_s);
        QImage logo(64, 64, QImage::Format_ARGB32);
        logo.fill(Qt::magenta);
        QVERIFY(logo.save(m_logo));
    }
    void panelShowsAndDrivesTheEntry();
    void aFlatpakOffersItsOwnConnectionName();
};

void TestTrayItem::panelShowsAndDrivesTheEntry()
{
    if (!QDBusConnection::sessionBus().isConnected())
        QSKIP("no session bus");
    // The panel runs on a connection of its own, like another process, under
    // a name of its own, so a real panel is left alone.
    QDBusConnection panel = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"panel"_s);
    const QString watcherName =
        u"org.greylocklabs.TestWatcher%1"_s.arg(QCoreApplication::applicationPid());
    FakeWatcher watcher;
    QVERIFY(panel.registerObject(u"/StatusNotifierWatcher"_s, &watcher,
                                 QDBusConnection::ExportScriptableSlots));
    QVERIFY(panel.registerService(watcherName));

    TrayItem tray(QDBusConnection::sessionBus(), m_logo, watcherName);
    tray.setMenu({{u"open"_s, u"Open Demo"_s},
                  {u"add"_s, u"Add a to-do"_s},
                  {},
                  {u"quit"_s, u"Quit Demo"_s}});
    tray.setVisible(true);
    QTRY_COMPARE(watcher.offered, QStringList{tray.serviceName()});

    // The entry answers from this process, so its event loop has to run.
    const auto ask = [&panel](const QDBusMessage &message) {
        QDBusPendingCall pending = panel.asyncCall(message);
        // A call that never ends comes back as an error, which the checks below catch.
        if (!QTest::qWaitFor([&pending] { return pending.isFinished(); }))
            return QDBusMessage();
        return pending.reply();
    };
    const auto property = [&](const QString &path, const QString &interface, const QString &name) {
        QDBusMessage get = QDBusMessage::createMethodCall(
            tray.serviceName(), path, u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
        get << interface << name;
        const QDBusReply<QDBusVariant> reply = ask(get);
        return reply.isValid() ? reply.value().variant() : QVariant();
    };
    QCOMPARE(
        property(u"/StatusNotifierItem"_s, u"org.kde.StatusNotifierItem"_s, u"Title"_s).toString(),
        greylock::identity::displayName());
    QCOMPARE(property(u"/StatusNotifierItem"_s, u"org.kde.StatusNotifierItem"_s, u"Menu"_s)
                 .value<QDBusObjectPath>()
                 .path(),
             u"/MenuBar"_s);
    // A name from the icon theme, or the logo's pixels when it has none.
    const QString icon =
        property(u"/StatusNotifierItem"_s, u"org.kde.StatusNotifierItem"_s, u"IconName"_s)
            .toString();
    const auto pixmaps = qdbus_cast<QList<DBusTrayImage>>(
        property(u"/StatusNotifierItem"_s, u"org.kde.StatusNotifierItem"_s, u"IconPixmap"_s)
            .value<QDBusArgument>());
    QVERIFY(!icon.isEmpty() || !pixmaps.isEmpty());
    for (const DBusTrayImage &image : pixmaps)
        QCOMPARE(image.pixels.size(), qsizetype(image.width) * image.height * 4);

    // The menu the app gave it, a line between its parts.
    QDBusMessage layout = QDBusMessage::createMethodCall(
        tray.serviceName(), u"/MenuBar"_s, u"com.canonical.dbusmenu"_s, u"GetLayout"_s);
    layout << 0 << -1 << QStringList();
    const QDBusMessage laidOut = ask(layout);
    QCOMPARE(laidOut.type(), QDBusMessage::ReplyMessage);
    const auto root = qdbus_cast<DBusMenuEntry>(laidOut.arguments().at(1));
    QStringList labels;
    for (const QVariant &child : root.children) {
        const auto entry = qdbus_cast<DBusMenuEntry>(child.value<QDBusArgument>());
        labels << entry.properties.value(u"label"_s, entry.properties.value(u"type"_s)).toString();
    }
    QCOMPARE(labels,
             (QStringList{u"Open Demo"_s, u"Add a to-do"_s, u"separator"_s, u"Quit Demo"_s}));

    // A click asks for the window; the menu's entries say which was picked.
    QSignalSpy opened(&tray, &TrayItem::activated);
    QSignalSpy picked(&tray, &TrayItem::triggered);
    // Plasma hands over the token Wayland wants for focus, then clicks.
    qunsetenv("XDG_ACTIVATION_TOKEN");
    const QDBusMessage given =
        ask(QDBusMessage::createMethodCall(tray.serviceName(), u"/StatusNotifierItem"_s,
                                           u"org.kde.StatusNotifierItem"_s,
                                           u"ProvideXdgActivationToken"_s)
            << u"token-from-panel"_s);
    QCOMPARE(given.type(), QDBusMessage::ReplyMessage);
    QCOMPARE(qgetenv("XDG_ACTIVATION_TOKEN"), QByteArray("token-from-panel"));
    qunsetenv("XDG_ACTIVATION_TOKEN");
    ask(QDBusMessage::createMethodCall(tray.serviceName(), u"/StatusNotifierItem"_s,
                                       u"org.kde.StatusNotifierItem"_s, u"Activate"_s)
        << 0 << 0);
    QTRY_COMPARE(opened.size(), 1);
    const auto click = [&](int id) {
        ask(QDBusMessage::createMethodCall(tray.serviceName(), u"/MenuBar"_s,
                                           u"com.canonical.dbusmenu"_s, u"Event"_s)
            << id << u"clicked"_s << QVariant::fromValue(QDBusVariant(0)) << uint(0));
    };
    click(2);
    QTRY_COMPARE(picked.size(), 1);
    QCOMPARE(picked.last().first().toString(), u"add"_s);
    // The line between entries is no entry.
    click(3);
    click(4);
    QTRY_COMPARE(picked.size(), 2);
    QCOMPARE(picked.last().first().toString(), u"quit"_s);

    // libdbusmenu, as in waybar, sends clicks as a group, naming the ids the menu lacks.
    QDBusMessage group = QDBusMessage::createMethodCall(
        tray.serviceName(), u"/MenuBar"_s, u"com.canonical.dbusmenu"_s, u"EventGroup"_s);
    group << QVariant::fromValue(QList<DBusMenuEvent>{{1, u"clicked"_s, QDBusVariant(u""_s), 0},
                                                      {9, u"clicked"_s, QDBusVariant(u""_s), 0}});
    const QDBusMessage grouped = ask(group);
    QCOMPARE(grouped.type(), QDBusMessage::ReplyMessage);
    QCOMPARE(qdbus_cast<QList<int>>(grouped.arguments().at(0)), QList<int>{9});
    QTRY_COMPARE(picked.size(), 3);
    QCOMPARE(picked.last().first().toString(), u"open"_s);
    QDBusMessage showing = QDBusMessage::createMethodCall(
        tray.serviceName(), u"/MenuBar"_s, u"com.canonical.dbusmenu"_s, u"AboutToShowGroup"_s);
    showing << QVariant::fromValue(QList<int>{0, 9});
    const QDBusMessage shown = ask(showing);
    QCOMPARE(shown.type(), QDBusMessage::ReplyMessage);
    QCOMPARE(qdbus_cast<QList<int>>(shown.arguments().at(0)), QList<int>{});
    QCOMPARE(qdbus_cast<QList<int>>(shown.arguments().at(1)), QList<int>{9});

    // Hidden, it leaves the bus.
    tray.setVisible(false);
    QTRY_VERIFY(!panel.interface()->isServiceRegistered(tray.serviceName()));

    panel.unregisterService(watcherName);
    QDBusConnection::disconnectFromBus(u"panel"_s);
}

void TestTrayItem::aFlatpakOffersItsOwnConnectionName()
{
    if (!QDBusConnection::sessionBus().isConnected())
        QSKIP("no session bus");
    QDBusConnection panel =
        QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"flatpak-panel"_s);
    const QString watcherName =
        u"org.greylocklabs.TestFlatpakWatcher%1"_s.arg(QCoreApplication::applicationPid());
    FakeWatcher watcher;
    QVERIFY(panel.registerObject(u"/StatusNotifierWatcher"_s, &watcher,
                                 QDBusConnection::ExportScriptableSlots));
    QVERIFY(panel.registerService(watcherName));

    // A sandbox may not own a name of its own choosing.
    qputenv("DEMO_FLATPAK", "1");
    const QDBusConnection app =
        QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"flatpak-app"_s);
    TrayItem tray(app, m_logo, watcherName);
    qputenv("DEMO_FLATPAK", "0");
    tray.setVisible(true);
    QTRY_COMPARE(watcher.offered, QStringList{app.baseService()});
    const QString usual =
        u"org.kde.StatusNotifierItem-%1-1"_s.arg(QCoreApplication::applicationPid());
    QVERIFY(!panel.interface()->isServiceRegistered(usual).value());

    // The panel reaches the entry under that name.
    QDBusMessage get =
        QDBusMessage::createMethodCall(app.baseService(), u"/StatusNotifierItem"_s,
                                       u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
    get << u"org.kde.StatusNotifierItem"_s << u"Title"_s;
    QDBusPendingCall pending = panel.asyncCall(get);
    QVERIFY(QTest::qWaitFor([&pending] { return pending.isFinished(); }));
    const QDBusReply<QDBusVariant> title = pending.reply();
    QVERIFY(title.isValid());
    QCOMPARE(title.value().variant().toString(), greylock::identity::displayName());
    tray.setVisible(false);
}

QTEST_GUILESS_MAIN(TestTrayItem)
#include "tst_trayitem.moc"
