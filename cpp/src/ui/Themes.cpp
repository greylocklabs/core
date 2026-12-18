#include "greylock/ui/Themes.h"

#include "greylock/ThemeLoader.h"
#include "greylock/ui/Theme.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QLoggingCategory>

#include <utility>

using namespace Qt::StringLiterals;

namespace greylock::ui {

namespace {

Q_LOGGING_CATEGORY(lcTheme, GREYLOCK_APP_DIR ".theme", QtInfoMsg)

QColor colorFor(const ThemeSpec::Colors &c, const QString &key)
{
    static const QHash<QString, QColor ThemeSpec::Colors::*> members{
        {u"background"_s, &ThemeSpec::Colors::background},
        {u"surface"_s, &ThemeSpec::Colors::surface},
        {u"surface-alt"_s, &ThemeSpec::Colors::surfaceAlt},
        {u"hairline"_s, &ThemeSpec::Colors::hairline},
        {u"border"_s, &ThemeSpec::Colors::border},
        {u"text"_s, &ThemeSpec::Colors::text},
        {u"text-muted"_s, &ThemeSpec::Colors::textMuted},
        {u"text-faint"_s, &ThemeSpec::Colors::textFaint},
        {u"accent"_s, &ThemeSpec::Colors::accent},
        {u"accent-text"_s, &ThemeSpec::Colors::accentText},
        {u"accent-edge"_s, &ThemeSpec::Colors::accentEdge},
        {u"edge"_s, &ThemeSpec::Colors::edge},
        {u"danger"_s, &ThemeSpec::Colors::danger},
    };
    const auto member = members.value(key);
    return member ? c.*member : QColor();
}

} // namespace

Themes::Themes(QObject *parent) : QObject(parent), m_library(ThemeLibrary::defaultFolder())
{
    connect(Theme::instance(), &Theme::changed, this, &Themes::changed);
}

Themes *Themes::instance()
{
    static auto *themes = new Themes(QCoreApplication::instance());
    return themes;
}

Themes *Themes::create(QQmlEngine *, QJSEngine *)
{
    Themes *themes = instance();
    QJSEngine::setObjectOwnership(themes, QJSEngine::CppOwnership);
    return themes;
}

void Themes::setStore(Read read, Write write)
{
    m_read = std::move(read);
    m_write = std::move(write);
    Q_EMIT changed();
}

QString Themes::remembered() const
{
    return m_read ? m_read() : m_remembered;
}

void Themes::remember(const QString &idOrPath)
{
    if (m_write)
        m_write(idOrPath);
    else
        m_remembered = idOrPath;
}

void Themes::restore()
{
    const QString theme = remembered();
    if (theme.isEmpty())
        return;
    const QStringList errors = Theme::instance()->load(theme);
    if (errors.isEmpty())
        return;
    qCWarning(lcTheme).noquote() << "the saved theme" << theme
                                 << "does not load, using the default:" << errors.join(u"; "_s);
    remember({});
}

QStringList Themes::applyForThisRun(const QString &idOrPath)
{
    const QStringList errors = Theme::instance()->load(idOrPath);
    if (errors.isEmpty()) {
        m_override = idOrPath;
        Q_EMIT changed();
    }
    return errors;
}

QVariantList Themes::available() const
{
    QVariantList themes;
    for (const QString &id : ThemeLoader::builtInIds())
        themes << QVariantMap{
            {u"id"_s, id}, {u"name"_s, ThemeLibrary::displayName(id)}, {u"editable"_s, false}};
    for (const QString &path : m_library.themes())
        themes << QVariantMap{
            {u"id"_s, path}, {u"name"_s, ThemeLibrary::displayName(path)}, {u"editable"_s, true}};
    return themes;
}

QString Themes::current() const
{
    if (!m_override.isEmpty())
        return m_override;
    const QString theme = remembered();
    return theme.isEmpty() ? ThemeLoader::defaultId() : theme;
}

bool Themes::editable() const
{
    return m_library.themes().contains(QFileInfo(current()).absoluteFilePath());
}

QVariantMap Themes::colors() const
{
    const ThemeSpec::Colors &c = Theme::instance()->spec().colors;
    QVariantMap map;
    for (const QString &key : ThemeLibrary::colorKeys())
        map.insert(key, colorFor(c, key));
    return map;
}

bool Themes::use(const QString &idOrPath)
{
    const QStringList errors = Theme::instance()->load(idOrPath);
    if (!errors.isEmpty())
        return fail(errors.join(u"; "_s));
    m_override.clear();
    remember(idOrPath == ThemeLoader::defaultId() ? QString() : idOrPath);
    clearError();
    Q_EMIT changed();
    return true;
}

bool Themes::customize()
{
    if (editable())
        return true;
    const QString name = tr("My %1").arg(ThemeLibrary::displayName(current()));
    const QString path = m_library.copy(current(), name);
    if (path.isEmpty())
        return fail(m_library.error());
    return use(path);
}

bool Themes::setColor(const QString &key, const QColor &color)
{
    if (!editable())
        return fail(tr("Built-in themes cannot be changed; customize a copy instead."));
    if (!m_library.setColor(current(), key, color))
        return fail(m_library.error());
    // Applied now rather than when the file watcher notices, so edits feel live.
    return use(current());
}

bool Themes::importFrom(const QUrl &file)
{
    const QString path = m_library.importTheme(file.toLocalFile());
    if (path.isEmpty())
        return fail(m_library.error());
    return use(path);
}

bool Themes::exportTo(const QUrl &file)
{
    if (!m_library.exportTheme(current(), file.toLocalFile()))
        return fail(m_library.error());
    clearError();
    return true;
}

bool Themes::removeCurrent()
{
    if (!editable())
        return fail(tr("Built-in themes cannot be deleted."));
    const QString path = current();
    useDefault();
    if (!m_library.remove(path))
        return fail(m_library.error());
    Q_EMIT changed();
    return true;
}

void Themes::useDefault()
{
    use(ThemeLoader::defaultId());
}

bool Themes::fail(const QString &message)
{
    m_error = message;
    Q_EMIT errorChanged();
    return false;
}

void Themes::clearError()
{
    if (m_error.isEmpty())
        return;
    m_error.clear();
    Q_EMIT errorChanged();
}

} // namespace greylock::ui
