#pragma once

#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QTimer>
#include <QVariantList>

class QKeyEvent;

namespace greylock::ui {

/// Turns vi mode's keys into actions. It watches a window's keys and leaves alone those typed
/// into a text field or into anything open over the window. A key, or a run of them such as
/// "gg", names an action, and the leader key starts a second key for the actions that have none
/// of their own. An app's router derives from it and says what its actions are.
class KeyEngine : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(KeyEngine)
    QML_UNCREATABLE("An app's KeyRouter derives from KeyEngine.")
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY windowChanged)
    Q_PROPERTY(bool viMode READ viMode WRITE setViMode NOTIFY settingsChanged)
    Q_PROPERTY(QString leaderKey READ leaderKey WRITE setLeaderKey NOTIFY settingsChanged)
    /// Milliseconds the leader waits for the next key; 0 waits until Escape.
    Q_PROPERTY(int leaderTimeout READ leaderTimeout WRITE setLeaderTimeout NOTIFY settingsChanged)
    /// "leader", or the start of a longer vi key such as "g", while waiting for the key that
    /// finishes a command; else empty.
    Q_PROPERTY(QString pending READ pending NOTIFY pendingChanged)
    /// The actions, as maps with at least `id`, `label`, `vi` and `leader`.
    Q_PROPERTY(QVariantList actions READ keyActions NOTIFY actionsChanged)

public:
    explicit KeyEngine(QObject *parent = nullptr);

    [[nodiscard]] QQuickWindow *window() const { return m_window; }
    void setWindow(QQuickWindow *window);
    [[nodiscard]] bool viMode() const { return m_viMode; }
    void setViMode(bool on);
    [[nodiscard]] QString leaderKey() const { return m_leaderKey; }
    void setLeaderKey(const QString &key);
    [[nodiscard]] int leaderTimeout() const { return m_leaderTimeout; }
    void setLeaderTimeout(int milliseconds);
    [[nodiscard]] QString pending() const { return m_pending; }

    [[nodiscard]] virtual QVariantList keyActions() const = 0;

    /// Feeds one typed key in vi mode. Returns whether the key was used.
    Q_INVOKABLE bool press(const QString &text);
    /// Stops waiting for the rest of a command.
    Q_INVOKABLE void cancel();

Q_SIGNALS:
    void triggered(const QString &id);
    void actionsChanged();
    void windowChanged();
    void settingsChanged();
    void pendingChanged();

protected:
    /// The action whose key after the leader is `key`, or empty.
    [[nodiscard]] virtual QString leaderAction(const QString &key) const;
    /// The action whose vi keys are `keys`, or empty. `partial` says whether `keys` begins a
    /// longer one.
    [[nodiscard]] virtual QString viAction(const QString &keys, bool *partial) const;
    /// The action for a key with Ctrl or Alt in vi mode, or empty to leave it to QML.
    [[nodiscard]] virtual QString controlAction(const QKeyEvent *event) const;

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setPending(const QString &pending);

    QPointer<QQuickWindow> m_window;
    bool m_viMode = false;
    QString m_leaderKey = QStringLiteral(",");
    int m_leaderTimeout = 5000;
    QString m_pending;
    QTimer m_timeout;
};

} // namespace greylock::ui
