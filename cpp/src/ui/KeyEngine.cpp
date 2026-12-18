#include "greylock/ui/KeyEngine.h"

#include <QKeyEvent>
#include <QQuickItem>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace greylock::ui {

namespace {

// A text field takes its own keys, and so does anything open over the window, such as a card or
// a menu.
bool keysTaken(const QQuickWindow *window)
{
    const QQuickItem *item = window ? window->activeFocusItem() : nullptr;
    if (item && (item->inherits("QQuickTextInput") || item->inherits("QQuickTextEdit")))
        return true;
    for (; item; item = item->parentItem()) {
        if (item->inherits("QQuickPopupItem"))
            return true;
    }
    return false;
}

} // namespace

KeyEngine::KeyEngine(QObject *parent) : QObject(parent)
{
    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout, this, &KeyEngine::cancel);
    connect(this, &KeyEngine::settingsChanged, this, [this] {
        if (!m_viMode)
            cancel();
    });
}

void KeyEngine::setWindow(QQuickWindow *window)
{
    if (m_window == window)
        return;
    if (m_window)
        m_window->removeEventFilter(this);
    m_window = window;
    if (m_window)
        m_window->installEventFilter(this);
    Q_EMIT windowChanged();
}

void KeyEngine::setViMode(bool on)
{
    if (m_viMode == on)
        return;
    m_viMode = on;
    Q_EMIT settingsChanged();
}

void KeyEngine::setLeaderKey(const QString &key)
{
    if (m_leaderKey == key)
        return;
    m_leaderKey = key;
    Q_EMIT settingsChanged();
}

void KeyEngine::setLeaderTimeout(int milliseconds)
{
    if (m_leaderTimeout == milliseconds)
        return;
    m_leaderTimeout = milliseconds;
    Q_EMIT settingsChanged();
}

QString KeyEngine::leaderAction(const QString &key) const
{
    for (const QVariant &action : keyActions()) {
        const QVariantMap map = action.toMap();
        if (map.value(u"leader"_s).toString() == key)
            return map.value(u"id"_s).toString();
    }
    return {};
}

QString KeyEngine::viAction(const QString &keys, bool *partial) const
{
    QString found;
    bool longer = false;
    for (const QVariant &action : keyActions()) {
        const QVariantMap map = action.toMap();
        const QString vi = map.value(u"vi"_s).toString();
        if (vi == keys && found.isEmpty())
            found = map.value(u"id"_s).toString();
        else if (vi.size() > keys.size() && vi.startsWith(keys))
            longer = true;
    }
    if (partial)
        *partial = longer;
    return found;
}

QString KeyEngine::controlAction(const QKeyEvent *) const
{
    return {};
}

bool KeyEngine::press(const QString &text)
{
    if (!m_viMode || text.isEmpty())
        return false;

    if (m_pending == u"leader") {
        cancel();
        if (const QString id = leaderAction(text); !id.isEmpty())
            Q_EMIT triggered(id);
        // Whatever followed the leader was meant for it.
        return true;
    }
    if (m_pending.isEmpty() && text == m_leaderKey) {
        setPending(u"leader"_s);
        if (m_leaderTimeout > 0)
            m_timeout.start(m_leaderTimeout);
        return true;
    }

    const QString keys = m_pending + text;
    bool partial = false;
    const QString id = viAction(keys, &partial);
    if (partial) {
        setPending(keys);
        m_timeout.start(std::max(m_leaderTimeout, 1000));
        return true;
    }
    const bool wasPending = !m_pending.isEmpty();
    cancel();
    if (!id.isEmpty()) {
        Q_EMIT triggered(id);
        return true;
    }
    // A start that leads nowhere lets the next key act on its own.
    return wasPending && press(text);
}

void KeyEngine::cancel()
{
    m_timeout.stop();
    setPending({});
}

void KeyEngine::setPending(const QString &pending)
{
    if (m_pending == pending)
        return;
    m_pending = pending;
    Q_EMIT pendingChanged();
}

bool KeyEngine::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::KeyPress || !m_viMode || keysTaken(m_window))
        return QObject::eventFilter(watched, event);
    const auto *key = static_cast<QKeyEvent *>(event);
    if (key->key() == Qt::Key_Escape && !m_pending.isEmpty()) {
        cancel();
        return true;
    }
    // Shortcuts with Ctrl or Alt are QML's, but for the app's own in vi mode, and Space presses a
    // focused button unless a command is under way.
    if (key->modifiers() & ~(Qt::ShiftModifier | Qt::KeypadModifier)) {
        const QString id = controlAction(key);
        if (id.isEmpty())
            return QObject::eventFilter(watched, event);
        cancel();
        Q_EMIT triggered(id);
        return true;
    }
    const QQuickItem *focus = m_window ? m_window->activeFocusItem() : nullptr;
    if (key->key() == Qt::Key_Space && m_pending.isEmpty() && focus &&
        focus->inherits("QQuickAbstractButton"))
        return QObject::eventFilter(watched, event);
    return press(key->text()) || QObject::eventFilter(watched, event);
}

} // namespace greylock::ui
