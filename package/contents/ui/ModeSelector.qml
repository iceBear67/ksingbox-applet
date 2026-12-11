import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

Item {
    id: root

    property var client: null

    readonly property var modes: [
        { "key": "rule", "label": i18n("Rule") },
        { "key": "global", "label": i18n("Global") },
        { "key": "direct", "label": i18n("Direct") }
    ]

    readonly property int selectedIndex: {
        if (!client) {
            return -1;
        }
        for (var i = 0; i < modes.length; ++i) {
            if (modes[i].key === client.mode) {
                return i;
            }
        }
        return -1;
    }

    implicitHeight: Kirigami.Units.gridUnit * 1.9
    enabled: client !== null && client.connected && !client.modeChanging
    opacity: enabled ? 1 : 0.55

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: Qt.rgba(Kirigami.Theme.textColor.r,
                       Kirigami.Theme.textColor.g,
                       Kirigami.Theme.textColor.b,
                       0.06)
        border.width: 1
        border.color: Qt.rgba(Kirigami.Theme.textColor.r,
                              Kirigami.Theme.textColor.g,
                              Kirigami.Theme.textColor.b,
                              0.12)
    }

    Rectangle {
        id: selection
        visible: root.selectedIndex >= 0 && root.width > 8
        x: 2 + root.selectedIndex * width
        y: 2
        width: (root.width - 4) / root.modes.length
        height: root.height - 4
        radius: height / 2
        color: Kirigami.Theme.highlightColor

        Behavior on x {
            NumberAnimation {
                duration: Kirigami.Units.shortDuration
                easing.type: Easing.OutCubic
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 2
        spacing: 0

        Repeater {
            model: root.modes
            delegate: Item {
                id: modeItem

                required property var modelData
                required property int index

                Layout.fillWidth: true
                Layout.fillHeight: true

                Rectangle {
                    anchors.fill: parent
                    radius: height / 2
                    color: hoverArea.containsMouse && modeItem.index !== root.selectedIndex
                        ? Qt.rgba(Kirigami.Theme.textColor.r,
                                  Kirigami.Theme.textColor.g,
                                  Kirigami.Theme.textColor.b,
                                  0.05)
                        : "transparent"
                }

                Text {
                    anchors.centerIn: parent
                    text: modeItem.modelData.label
                    color: modeItem.index === root.selectedIndex
                        ? Kirigami.Theme.highlightedTextColor
                        : Kirigami.Theme.textColor
                    font.pixelSize: Kirigami.Theme.defaultFont.pixelSize
                    font.weight: modeItem.index === root.selectedIndex ? Font.Medium : Font.Normal
                }

                MouseArea {
                    id: hoverArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (root.client) {
                            root.client.mode = modeItem.modelData.key;
                        }
                    }
                }
            }
        }
    }
}
