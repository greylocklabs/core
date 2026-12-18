import Greylock.Ui
import QtQuick
import QtQuick.Controls

/// Says a newer release is out, and how to install it: the app comes from the
/// system's package manager, which needs a terminal for its password.
Popup {
    id: root

    /// The app's name, as its users know it.
    required property string appName
    /// The version running, and the newer one out.
    required property string version
    required property string update
    /// Where the newer release's notes are.
    required property url updatePage
    /// What updates it from a terminal.
    required property string command

    anchors.centerIn: Overlay.overlay
    width: 420
    padding: Theme.space6
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    Overlay.modal: Scrim {}

    enter: Transition {
        NumberAnimation {
            property: "scale"
            from: 0.94
            to: 1
            duration: Theme.durMed
            easing.type: Theme.easingBounce
            easing.overshoot: Theme.bounce
        }
        NumberAnimation {
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.durFast
        }
    }

    background: Rectangle {
        radius: Theme.radiusXl
        color: Theme.surface
        border.color: Theme.border

        SoftShadow {
            anchors.fill: parent
            radius: parent.radius
        }
    }

    contentItem: Column {
        spacing: Theme.space4

        Item {
            width: parent.width
            height: heading.height

            Column {
                id: heading
                width: parent.width - close.width - Theme.space3
                spacing: Theme.space1

                Text {
                    width: parent.width
                    text: qsTr("%1 %2 is out").arg(root.appName).arg(root.update)
                    wrapMode: Text.Wrap
                    color: Theme.text
                    font.family: Theme.displayFontFamily
                    font.pixelSize: Theme.textXl
                    font.weight: Theme.weightBold
                }
                Text {
                    text: qsTr("You have %1.").arg(root.version)
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    font.weight: Theme.weightBold
                }
            }
            CloseButton {
                id: close
                anchors.right: parent.right
                onClicked: root.close()
            }
        }

        Text {
            width: parent.width
            text: qsTr("Update it from a terminal, then open %1 again:").arg(root.appName)
            wrapMode: Text.Wrap
            color: Theme.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textMd
        }

        // As tall as the button needs, with room around it, its raised edge included.
        Rectangle {
            width: parent.width
            height: Math.max(command.implicitHeight, copy.height + Theme.stickerEdge) + 2
                    * Theme.space3

            radius: Theme.radiusMd
            color: Theme.surfaceAlt

            Text {
                id: command
                anchors {
                    left: parent.left
                    leftMargin: Theme.space4
                    verticalCenter: parent.verticalCenter
                }
                text: root.command
                color: Theme.text
                font.family: Theme.monoFontFamily
                font.pixelSize: Theme.textMd
            }
            StickerButton {
                id: copy

                anchors {
                    right: parent.right
                    rightMargin: Theme.space3
                    verticalCenter: parent.verticalCenter
                    verticalCenterOffset: -Theme.stickerEdge / 2
                }
                text: copied.running ? qsTr("Copied") : qsTr("Copy")
                onClicked: {
                    clipboard.text = command.text
                    clipboard.selectAll()
                    clipboard.copy()
                    copied.restart()
                }

                // QML has no clipboard of its own; a hidden editor's copy reaches it.
                TextEdit {
                    id: clipboard
                    visible: false
                }

                Timer {
                    id: copied
                    interval: 2000
                }
            }
        }

        StickerButton {
            text: qsTr("What's new in %1").arg(root.update)
            onClicked: Qt.openUrlExternally(root.updatePage)
        }

        Text {
            width: parent.width
            text: qsTr("%1 looks for new releases once a day. Settings can turn that off.").arg(
                      root.appName)
            wrapMode: Text.Wrap
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
    }
}
