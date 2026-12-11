import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

import "format.js" as Format

Item {
    id: compact

    property var client: null
    property var plasmoidItem: null
    property bool showChart: true

    readonly property color downloadColor: Kirigami.Theme.highlightColor
    readonly property color uploadColor: "#e8a33d"
    readonly property bool vertical: Plasmoid.formFactor === PlasmaCore.Types.Vertical
    readonly property int speedWidth: vertical
        ? Kirigami.Units.gridUnit * 2.2
        : Kirigami.Units.gridUnit * 2.5

    implicitWidth: layout.implicitWidth + (vertical ? 0 : Kirigami.Units.smallSpacing * 2)
    implicitHeight: layout.implicitHeight + Kirigami.Units.smallSpacing

    Layout.minimumWidth: implicitWidth
    Layout.preferredWidth: implicitWidth
    Layout.minimumHeight: implicitHeight
    Layout.preferredHeight: implicitHeight
    clip: true

    GridLayout {
        id: layout
        anchors.centerIn: parent
        columns: compact.vertical ? 1 : 3
        rowSpacing: 0
        columnSpacing: Kirigami.Units.smallSpacing

        Kirigami.Icon {
            source: compact.client && compact.client.connected
                ? "network-vpn-symbolic"
                : "network-disconnect-symbolic"
            implicitWidth: Kirigami.Units.iconSizes.small
            implicitHeight: Kirigami.Units.iconSizes.small
            Layout.alignment: compact.vertical ? Qt.AlignHCenter : Qt.AlignVCenter
        }

        TrafficChart {
            visible: compact.showChart && !compact.vertical
            Layout.preferredWidth: Kirigami.Units.gridUnit * 2.4
            Layout.preferredHeight: Kirigami.Units.iconSizes.small
            history: compact.client ? compact.client.trafficHistory : []
            windowSeconds: 30
            minimal: true
            downloadColor: compact.downloadColor
            uploadColor: compact.uploadColor
        }

        ColumnLayout {
            spacing: 0
            Layout.alignment: Qt.AlignHCenter

            RowLayout {
                spacing: 2
                Kirigami.Icon {
                    source: "arrow-down-symbolic"
                    color: compact.downloadColor
                    visible: !compact.vertical
                    implicitWidth: 12
                    implicitHeight: 12
                }
                Text {
                    text: compact.client ? Format.shortSpeed(compact.client.downloadSpeed) : "0"
                    Layout.preferredWidth: compact.speedWidth
                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideRight
                    font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                }
            }
            RowLayout {
                spacing: 2
                Kirigami.Icon {
                    source: "arrow-up-symbolic"
                    color: compact.uploadColor
                    visible: !compact.vertical
                    implicitWidth: 12
                    implicitHeight: 12
                }
                Text {
                    text: compact.client ? Format.shortSpeed(compact.client.uploadSpeed) : "0"
                    Layout.preferredWidth: compact.speedWidth
                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideRight
                    font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: {
            if (plasmoidItem) {
                plasmoidItem.expanded = !plasmoidItem.expanded;
            }
        }
    }
}
