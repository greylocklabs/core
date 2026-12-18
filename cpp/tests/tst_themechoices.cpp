#include "greylock/Identity.h"
#include "greylock/ThemeLoader.h"
#include "greylock/ui/Theme.h"
#include "greylock/ui/Themes.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace greylock::ui;
using namespace Qt::StringLiterals;

/// The theme choices, remembered in a stand-in for an app's settings.
class TestThemes : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void customizeMakesAnEditableCopy();
    void builtInsCannotBeEdited();
    void removeCurrentGoesBackToDefault();
    void restoreForgetsAThemeThatNoLongerLoads();
    void overrideShowsWithoutBeingRemembered();

private:
    QTemporaryDir m_dir;
    QString m_stored;
    Themes *themes() { return Themes::instance(); }
};

void TestThemes::initTestCase()
{
    // The user's themes folder is never touched.
    qputenv("XDG_CONFIG_HOME", m_dir.filePath(u"config"_s).toUtf8());
    themes()->setStore([this] { return m_stored; },
                       [this](const QString &theme) { m_stored = theme; });
}

void TestThemes::init()
{
    themes()->useDefault();
}

void TestThemes::customizeMakesAnEditableCopy()
{
    QVERIFY(!themes()->editable());
    QVERIFY(themes()->customize());

    QVERIFY(themes()->editable());
    const QString path = themes()->current();
    QVERIFY(path.startsWith(
        m_dir.filePath(u"config/"_s + greylock::identity::dirName() + u"/themes"_s)));
    QCOMPARE(m_stored, path);

    QVERIFY2(themes()->setColor(u"accent"_s, QColor(u"#33cc99"_s)), qPrintable(themes()->error()));
    QCOMPARE(Theme::instance()->spec().colors.accent, QColor(u"#33cc99"_s));
    QCOMPARE(themes()->colors().value(u"accent"_s).value<QColor>(), QColor(u"#33cc99"_s));
    QVERIFY(themes()->removeCurrent());
}

void TestThemes::builtInsCannotBeEdited()
{
    QVERIFY(!themes()->setColor(u"accent"_s, QColor(u"#000000"_s)));
    QVERIFY(!themes()->error().isEmpty());
    QCOMPARE(Theme::instance()->spec().colors.accent,
             greylock::ThemeLoader::defaultTheme().colors.accent);
}

void TestThemes::removeCurrentGoesBackToDefault()
{
    QVERIFY(themes()->customize());
    const QString path = themes()->current();

    QVERIFY(themes()->removeCurrent());

    QVERIFY(!QFile::exists(path));
    QCOMPARE(themes()->current(), greylock::ThemeLoader::defaultId());
    QVERIFY(m_stored.isEmpty());
    QVERIFY(!themes()->editable());
}

void TestThemes::restoreForgetsAThemeThatNoLongerLoads()
{
    m_stored = m_dir.filePath(u"gone.toml"_s);
    themes()->restore();
    QVERIFY(m_stored.isEmpty());
    QCOMPARE(Theme::instance()->spec().name, greylock::ThemeLoader::defaultTheme().name);
}

void TestThemes::overrideShowsWithoutBeingRemembered()
{
    const QString file = m_dir.filePath(u"bright.toml"_s);
    QFile out(file);
    QVERIFY(out.open(QIODevice::WriteOnly));
    out.write("[theme]\nname = \"Bright\"\n[colors]\naccent = \"#ffcc00\"\n");
    out.close();

    QVERIFY(themes()->applyForThisRun(file).isEmpty());

    // The picker, Export and Customize act on what is on screen.
    QCOMPARE(themes()->current(), file);
    QCOMPARE(Theme::instance()->spec().colors.accent, QColor(u"#ffcc00"_s));
    QVERIFY(m_stored.isEmpty());

    // Choosing a theme ends the override.
    themes()->useDefault();
    QCOMPARE(themes()->current(), greylock::ThemeLoader::defaultId());
}

QTEST_MAIN(TestThemes)
#include "tst_themechoices.moc"
