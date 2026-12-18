#include "greylock/Color.h"
#include "greylock/ThemeLoader.h"
#include "greylock/ui/Theme.h"

#include <QDir>
#include <QFile>
#include <QFont>
#include <QFontInfo>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QtQml/qqmlextensionplugin.h>

#include <memory>

Q_IMPORT_QML_PLUGIN(Greylock_UiPlugin)

using greylock::ui::Theme;
using namespace Qt::StringLiterals;

namespace {

void writeFile(const QString &path, const QByteArray &contents)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write(contents);
}

} // namespace

class TestGreylockUi : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase() { QQuickStyle::setStyle(u"Basic"_s); }
    void startsWithTheDefaultTheme();
    void loadsAFileAndReloadsOnEdit();
    void aBrokenEditKeepsTheLastGoodTheme();
    void aBuiltInIdIgnoresAFileOfTheSameName();
    void everyBuiltInThemeReads();
    void bundlesItsFonts();
    void scalesItsTextAsTheDesktopAndSettingsSay();
    void everyComponentLoads_data();
    void everyComponentLoads();
};

void TestGreylockUi::startsWithTheDefaultTheme()
{
    QCOMPARE(Theme::instance()->name(), greylock::ThemeLoader::defaultTheme().name);
}

void TestGreylockUi::loadsAFileAndReloadsOnEdit()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(u"mine.toml"_s);
    writeFile(path, "[theme]\nname = \"Mine\"\n[colors]\naccent = \"#5b8def\"\n");

    Theme *theme = Theme::instance();
    QVERIFY(theme->load(path).isEmpty());
    QCOMPARE(theme->name(), u"Mine"_s);
    QCOMPARE(theme->accent(), QColor("#5b8def"));

    QSignalSpy changed(theme, &Theme::changed);
    writeFile(path, "[theme]\nname = \"Mine\"\n[colors]\naccent = \"#2fa98c\"\n");
    QVERIFY(changed.wait(3000));
    QCOMPARE(theme->accent(), QColor("#2fa98c"));
}

void TestGreylockUi::aBrokenEditKeepsTheLastGoodTheme()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(u"mine.toml"_s);
    writeFile(path, "[colors]\naccent = \"#5b8def\"\n");
    Theme *theme = Theme::instance();
    QVERIFY(theme->load(path).isEmpty());

    QSignalSpy changed(theme, &Theme::changed);
    writeFile(path, "[colors]\naccent = \n");
    QTest::qWait(500);
    QCOMPARE(changed.size(), 0);
    QCOMPARE(theme->accent(), QColor("#5b8def"));
}

void TestGreylockUi::aBuiltInIdIgnoresAFileOfTheSameName()
{
    // A file called "callie" in the working directory is not mistaken for the built-in theme of
    // that name and watched in its place.
    QTemporaryDir dir;
    const QString previous = QDir::currentPath();
    QDir::setCurrent(dir.path());
    const QString impostor = dir.filePath(u"callie"_s);
    writeFile(impostor, "not a theme");

    Theme *theme = Theme::instance();
    QVERIFY(theme->load(u"callie"_s).isEmpty());
    QSignalSpy changed(theme, &Theme::changed);
    writeFile(impostor, "[theme]\nname = \"Impostor\"\n");
    QTest::qWait(500);
    QCOMPARE(changed.size(), 0);
    QCOMPARE(theme->name(), u"Callie"_s);

    QDir::setCurrent(previous);
}

void TestGreylockUi::everyBuiltInThemeReads()
{
    Theme *theme = Theme::instance();
    for (const QString &id : greylock::ThemeLoader::builtInIds()) {
        QVERIFY2(theme->load(id).isEmpty(), qPrintable(id));
        QVERIFY2(theme->warnings().isEmpty(),
                 qPrintable(id + u": "_s + theme->warnings().join(u"; "_s)));
        // A filled red button's label reads as body text does.
        QVERIFY2(greylock::color::contrastRatio(theme->dangerText(), theme->danger()) >= 4.5,
                 qPrintable(id));
        QVERIFY(theme->dangerText() == theme->text() || theme->dangerText() == theme->bg());
        // A plain button's edge shows against the background, as a primary button's does, and
        // sits under its face rather than lighter than it.
        QVERIFY2(greylock::color::contrastRatio(theme->buttonEdge(), theme->bg()) >= 1.15,
                 qPrintable(id));
        QVERIFY2(theme->buttonEdge().lightnessF() <= theme->surfaceAlt().lightnessF(),
                 qPrintable(id));
        QCOMPARE(theme->swatches().size(), 13);
    }
    QVERIFY(theme->load(u"callie"_s).isEmpty());
}

void TestGreylockUi::bundlesItsFonts()
{
    Theme::instance();
    // The bundled fonts, or the same typefaces installed on the system, which Qt then lists by
    // foundry, as "Nunito [NeWT]", rather than a stand-in.
    for (const QString &family : {u"Nunito"_s, u"Fraunces"_s}) {
        const QString found = QFontInfo(QFont(family)).family();
        QVERIFY2(found == family || found.startsWith(family + u" ["_s), qPrintable(found));
    }
}

void TestGreylockUi::scalesItsTextAsTheDesktopAndSettingsSay()
{
    Theme *theme = Theme::instance();
    QCOMPARE(theme->textLg(), 15);
    QSignalSpy changed(theme, &Theme::textScaleChanged);
    theme->setDesktopTextScale(1.25);
    theme->setUserTextScale(1.2);
    QCOMPARE(changed.size(), 2);
    QCOMPARE(theme->textScale(), 1.5);
    QCOMPARE(theme->textLg(), 23);
    QCOMPARE(theme->textSm(), 18);
    QCOMPARE(theme->scaled(20), 30);
    // Spacing stays as it is.
    QCOMPARE(theme->space4(), 12);
    theme->setUserTextScale(1.2);
    QCOMPARE(changed.size(), 2);
    theme->setDesktopTextScale(1);
    theme->setUserTextScale(1);
    QCOMPARE(theme->textLg(), 15);
}

void TestGreylockUi::everyComponentLoads_data()
{
    QTest::addColumn<QString>("source");
    QTest::newRow("Badge") << u"Badge { count: 3 }"_s;
    QTest::newRow("CheckBox") << u"CheckBox { text: \"Done\"; checked: true }"_s;
    QTest::newRow("CloseButton") << u"CloseButton {}"_s;
    QTest::newRow("DangerButton") << u"DangerButton { label: \"Delete\" }"_s;
    QTest::newRow("DatePicker") << u"DatePicker { placeholder: \"No day\" }"_s;
    QTest::newRow("DatePicker, typed")
        << u"DatePicker { day: new Date(2026, 0, 5); firstDay: 1; today: new Date(2026, 0, 2); dayNamed: words => new Date(NaN) }"_s;
    QTest::newRow("Dropdown")
        << u"Dropdown { model: [{ id: 1, name: \"One\" }]; currentValue: 1 }"_s;
    QTest::newRow("Field") << u"Field { placeholderText: \"Name\" }"_s;
    QTest::newRow("FormRow") << u"FormRow { label: \"Name\" }"_s;
    QTest::newRow("Glyph") << u"Glyph { name: \"close\" }"_s;
    QTest::newRow("IconButton") << u"IconButton { glyph: \"plus\" }"_s;
    QTest::newRow("KeyCap") << u"KeyCap { keys: \"Ctrl+K\" }"_s;
    QTest::newRow("LazyPopup") << u"LazyPopup { sourceComponent: Tip { text: \"Hi\" } }"_s;
    QTest::newRow("Logo") << u"Logo { image: \"\" }"_s;
    QTest::newRow("MenuCard")
        << u"MenuCard { MenuEntry { text: \"Open\"; glyph: \"plus\"; keys: \"Ctrl+O\" } }"_s;
    QTest::newRow("PickerButton") << u"PickerButton { text: \"Week\" }"_s;
    QTest::newRow("PillButton") << u"PillButton { label: \"Today\" }"_s;
    QTest::newRow("ResizeFrame") << u"ResizeFrame {}"_s;
    QTest::newRow("Scrim") << u"Scrim {}"_s;
    QTest::newRow("SoftShadow") << u"SoftShadow { width: 40; height: 20 }"_s;
    QTest::newRow("StickerButton")
        << u"StickerButton { text: \"Save\"; glyph: \"refresh\"; spinning: true }"_s;
    QTest::newRow("SuggestionPopup")
        << u"SuggestionPopup { items: [{ text: \"One\" }]; iconFor: item => ({ name: \"note\", color: \"red\" }) }"_s;
    QTest::newRow("SwitcherRow") << u"SwitcherRow { text: \"Row\"; detail: \"Ctrl+N\" }"_s;
    QTest::newRow("ThemeEditor") << u"ThemeEditor {}"_s;
    QTest::newRow("Tip") << u"Tip { text: \"A tip\" }"_s;
    QTest::newRow("Toggle") << u"Toggle { text: \"On\"; checked: true }"_s;
    QTest::newRow("UpdateDialog")
        << u"UpdateDialog { appName: \"App\"; version: \"1.0\"; update: \"1.1\"; updatePage: \"https://example.org\"; command: \"app upgrade\" }"_s;
    QTest::newRow("WindowControls") << u"WindowControls { buttons: [\"close\"] }"_s;
}

void TestGreylockUi::everyComponentLoads()
{
    QFETCH(QString, source);
    // Each is made without a QML error or warning, with only Greylock.Ui imported.
    QTest::failOnWarning();
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(
        ("import Greylock.Ui\nimport QtQuick\nItem { width: 200; height: 100\n" + source + "\n}\n")
            .toUtf8(),
        QUrl(u"qrc:/test.qml"_s));
    std::unique_ptr<QObject> made(component.create());
    QVERIFY2(made, qPrintable(component.errorString()));
}

QTEST_MAIN(TestGreylockUi)
#include "tst_greylockui.moc"
