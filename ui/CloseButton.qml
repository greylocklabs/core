import Greylock.Ui
import QtQuick

/// The X that closes a popup or dialog. Whoever places it says what closing does, and clears the
/// tip when Escape does something else.
StickerButton {
    objectName: "close"
    tip: qsTr("Close (Esc)")
    glyph: "close"
    Accessible.name: qsTr("Close")
}
