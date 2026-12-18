#include "greylock/ui/KeyEngine.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Greylock_UiPlugin)

using namespace greylock::ui;
using namespace Qt::StringLiterals;

namespace {

/// A router with a few actions, as an app's would have.
class Router : public KeyEngine
{
public:
    [[nodiscard]] QVariantList keyActions() const override
    {
        return {
            QVariantMap{{u"id"_s, u"down"_s},
                        {u"label"_s, u"Down"_s},
                        {u"vi"_s, u"j"_s},
                        {u"leader"_s, QString()}},
            QVariantMap{{u"id"_s, u"up"_s},
                        {u"label"_s, u"Up"_s},
                        {u"vi"_s, u"k"_s},
                        {u"leader"_s, QString()}},
            QVariantMap{{u"id"_s, u"top"_s},
                        {u"label"_s, u"Top"_s},
                        {u"vi"_s, u"gg"_s},
                        {u"leader"_s, QString()}},
            QVariantMap{{u"id"_s, u"month"_s},
                        {u"label"_s, u"Month"_s},
                        {u"vi"_s, QString()},
                        {u"leader"_s, u"m"_s}},
        };
    }
};

} // namespace

class TestKeyEngine : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void keysAct();
    void aStartWaitsForTheRest();
    void theLeaderTakesTheNextKey();
    void theLeaderGivesUpAfterItsTimeout();
    void offLetsKeysThrough();
    void whichKeyShowsWhatFollowsTheLeader();

private:
    std::unique_ptr<Router> m_router;
    std::unique_ptr<QSignalSpy> m_triggered;

    [[nodiscard]] QStringList triggered() const
    {
        QStringList ids;
        for (const QList<QVariant> &call : *m_triggered)
            ids << call.first().toString();
        return ids;
    }
};

void TestKeyEngine::init()
{
    m_router = std::make_unique<Router>();
    m_router->setViMode(true);
    m_triggered = std::make_unique<QSignalSpy>(m_router.get(), &KeyEngine::triggered);
}

void TestKeyEngine::keysAct()
{
    QVERIFY(m_router->press(u"j"_s));
    QVERIFY(m_router->press(u"k"_s));
    QVERIFY(!m_router->press(u"x"_s));
    QCOMPARE(triggered(), (QStringList{u"down"_s, u"up"_s}));
}

void TestKeyEngine::aStartWaitsForTheRest()
{
    QVERIFY(m_router->press(u"g"_s));
    QCOMPARE(m_router->pending(), u"g"_s);
    QVERIFY(m_router->press(u"g"_s));
    QCOMPARE(m_router->pending(), QString());
    // A start that leads nowhere lets the next key act on its own.
    m_router->press(u"g"_s);
    QVERIFY(m_router->press(u"k"_s));
    QCOMPARE(triggered(), (QStringList{u"top"_s, u"up"_s}));
}

void TestKeyEngine::theLeaderTakesTheNextKey()
{
    QVERIFY(m_router->press(u","_s));
    QCOMPARE(m_router->pending(), u"leader"_s);
    QVERIFY(m_router->press(u"m"_s));
    // A key the leader does not know is swallowed, not acted on.
    m_router->press(u","_s);
    QVERIFY(m_router->press(u"j"_s));
    QCOMPARE(triggered(), QStringList{u"month"_s});

    m_router->setLeaderKey(u" "_s);
    QVERIFY(!m_router->press(u","_s));
    m_router->press(u" "_s);
    m_router->press(u"m"_s);
    QCOMPARE(triggered().size(), 2);
}

void TestKeyEngine::theLeaderGivesUpAfterItsTimeout()
{
    m_router->setLeaderTimeout(50);
    m_router->press(u","_s);
    QTRY_COMPARE(m_router->pending(), QString());
    m_router->press(u"j"_s);
    QCOMPARE(triggered(), QStringList{u"down"_s});

    // With no timeout, it waits until told to stop.
    m_router->setLeaderTimeout(0);
    m_router->press(u","_s);
    QTest::qWait(100);
    QCOMPARE(m_router->pending(), u"leader"_s);
    m_router->cancel();
    QCOMPARE(m_router->pending(), QString());
}

void TestKeyEngine::offLetsKeysThrough()
{
    m_router->press(u","_s);
    // Turning vi mode off drops a command half typed.
    m_router->setViMode(false);
    QCOMPARE(m_router->pending(), QString());
    QVERIFY(!m_router->press(u"j"_s));
    QVERIFY(triggered().isEmpty());
}

void TestKeyEngine::whichKeyShowsWhatFollowsTheLeader()
{
    QTest::failOnWarning();
    QQuickWindow window;
    window.resize(600, 400);
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData("import Greylock.Ui\nWhichKey {}\n", QUrl(u"qrc:/test.qml"_s));
    std::unique_ptr<QObject> panel(component.createWithInitialProperties(
        {{u"router"_s, QVariant::fromValue(static_cast<KeyEngine *>(m_router.get()))},
         {u"parent"_s, QVariant::fromValue(window.contentItem())}}));
    QVERIFY2(panel, qPrintable(component.errorString()));
    QCOMPARE(panel->property("commands").toList().size(), 1);

    // Shown once the leader has waited a moment, and gone with the next key.
    QVERIFY(!panel->property("shown").toBool());
    m_router->press(u","_s);
    QTRY_VERIFY(panel->property("shown").toBool());
    m_router->press(u"m"_s);
    QTRY_VERIFY(!panel->property("shown").toBool());
}

QTEST_MAIN(TestKeyEngine)
#include "tst_keyengine.moc"
