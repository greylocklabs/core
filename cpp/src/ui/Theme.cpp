#include "greylock/ui/Theme.h"

#include "greylock/Color.h"
#include "greylock/ThemeLoader.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QFontDatabase>
#include <QLoggingCategory>
#include <QTimer>

#include <algorithm>

namespace {

Q_LOGGING_CATEGORY(lcTheme, GREYLOCK_APP_DIR ".theme", QtInfoMsg)

} // namespace

namespace greylock::ui {

Theme::Theme(QObject *parent)
    : QObject(parent), m_spec(greylock::ThemeLoader::defaultTheme()),
      m_watcher(new QFileSystemWatcher(this))
{
    // Bundled so the default theme looks the same everywhere; a theme may still name any
    // installed family.
    for (const char *font :
         {":/greylock/fonts/Nunito-Variable.ttf", ":/greylock/fonts/Fraunces-Variable.ttf"}) {
        if (QFontDatabase::addApplicationFont(QString::fromLatin1(font)) < 0)
            qCWarning(lcTheme) << "could not load the bundled font" << font;
    }
    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, [this] {
        // Editors often save by writing a new file and renaming it, which briefly removes the
        // watched path, so reload a moment later and watch it again.
        QTimer::singleShot(100, this, &Theme::reloadWatchedFile);
    });
}

Theme *Theme::instance()
{
    static Theme *theme = new Theme(QCoreApplication::instance());
    return theme;
}

Theme *Theme::create(QQmlEngine *, QJSEngine *)
{
    Theme *theme = instance();
    QJSEngine::setObjectOwnership(theme, QJSEngine::CppOwnership);
    return theme;
}

void Theme::setDesktopTextScale(qreal scale)
{
    scale = std::clamp(scale, 0.5, 3.0);
    if (qFuzzyCompare(scale, m_desktopTextScale))
        return;
    m_desktopTextScale = scale;
    Q_EMIT textScaleChanged();
}

void Theme::setUserTextScale(qreal scale)
{
    scale = std::clamp(scale, 0.5, 3.0);
    if (qFuzzyCompare(scale, m_userTextScale))
        return;
    m_userTextScale = scale;
    Q_EMIT textScaleChanged();
}

QStringList Theme::load(const QString &idOrPath)
{
    const greylock::ThemeLoadResult result = greylock::ThemeLoader::load(idOrPath);
    if (!result.ok())
        return result.errors;

    if (!m_watchedPath.isEmpty())
        m_watcher->removePath(m_watchedPath);
    m_watchedPath = greylock::ThemeLoader::isPath(idOrPath) ? QFileInfo(idOrPath).absoluteFilePath()
                                                            : QString();
    if (!m_watchedPath.isEmpty())
        m_watcher->addPath(m_watchedPath);

    m_spec = result.theme;
    m_warnings = result.warnings;
    qCInfo(lcTheme) << "loaded theme" << m_spec.name << "from" << idOrPath;
    for (const QString &warning : m_warnings)
        qCInfo(lcTheme) << "theme warning:" << warning;
    Q_EMIT changed();
    return {};
}

void Theme::reloadWatchedFile()
{
    if (m_watchedPath.isEmpty())
        return;
    if (!m_watcher->files().contains(m_watchedPath) && QFileInfo::exists(m_watchedPath))
        m_watcher->addPath(m_watchedPath);

    const greylock::ThemeLoadResult result =
        greylock::ThemeLoader::loadFile(m_watchedPath, greylock::ThemeLoader::defaultTheme());
    if (!result.ok()) {
        // A half-typed edit should not wipe the look; keep the last good theme.
        for (const QString &error : result.errors)
            qCWarning(lcTheme).noquote() << m_watchedPath << "not applied:" << error;
        return;
    }
    m_spec = result.theme;
    m_warnings = result.warnings;
    qCInfo(lcTheme) << "reloaded theme" << m_spec.name;
    Q_EMIT changed();
}

QColor Theme::tint(const QColor &color, qreal alpha) const
{
    QColor tinted = color;
    tinted.setAlphaF(float(alpha));
    return tinted;
}

double Theme::contrast(const QColor &a, const QColor &b) const
{
    return greylock::color::contrastRatio(a, b);
}

QColor Theme::dangerText() const
{
    // Whichever of the theme's own text and background reads better on the red.
    const QColor &red = m_spec.colors.danger;
    const QColor &text = m_spec.colors.text, &ground = m_spec.colors.background;
    return greylock::color::contrastRatio(text, red) >= greylock::color::contrastRatio(ground, red)
               ? text
               : ground;
}

QColor Theme::buttonEdge() const
{
    const QColor accent = m_spec.colors.accent.toHsl();
    const QColor accentEdge = m_spec.colors.accentEdge.toHsl();
    const double darkening =
        accent.lightnessF() > 0
            ? std::clamp<double>(accentEdge.lightnessF() / accent.lightnessF(), 0.0, 1.0)
            : 1.0;
    const QColor face = m_spec.colors.surfaceAlt.toHsl();
    double lightness = face.lightnessF() * darkening;
    // On a dark background a plain button's face is barely lighter than it, and an edge darker
    // still would vanish: it stays a step above the background, under the face.
    const double ground = m_spec.colors.background.toHsl().lightnessF();
    if (ground < face.lightnessF())
        lightness = std::min<double>(face.lightnessF(), std::max(lightness, ground + 0.06));
    return QColor::fromHslF(face.hslHueF(), face.hslSaturationF(), float(lightness)).toRgb();
}

QColor Theme::shadowColor() const
{
    QColor shadow = m_spec.shadow.color;
    shadow.setAlphaF(float(m_spec.shadow.opacity));
    return shadow;
}

QVariantList Theme::swatches() const
{
    const greylock::ThemeSpec::Colors &c = m_spec.colors;
    const std::pair<const char *, QColor> tokens[] = {
        {"background", c.background},  {"surface", c.surface},      {"surface-alt", c.surfaceAlt},
        {"hairline", c.hairline},      {"border", c.border},        {"text", c.text},
        {"text-muted", c.textMuted},   {"text-faint", c.textFaint}, {"accent", c.accent},
        {"accent-text", c.accentText}, {"danger", c.danger},        {"edge", c.edge},
        {"accent-edge", c.accentEdge},
    };
    QVariantList list;
    for (const auto &[name, color] : tokens)
        list.append(QVariantMap{{QStringLiteral("name"), QLatin1String(name)},
                                {QStringLiteral("color"), color}});
    return list;
}

} // namespace greylock::ui
