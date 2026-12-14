import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents3
import org.kde.plasma.extras as PlasmaExtras

import "format.js" as Format

ColumnLayout {
    id: root

    property var client: null

    readonly property var connectionModel: client ? client.connections : null
    readonly property color downloadColor: Kirigami.Theme.highlightColor
    readonly property color uploadColor: "#e8a33d"
    readonly property color hairlineColor: Qt.rgba(Kirigami.Theme.textColor.r,
                                                   Kirigami.Theme.textColor.g,
                                                   Kirigami.Theme.textColor.b,
                                                   0.12)

    readonly property var sortOptions: [
        { "key": "newest", "label": i18n("Newest") },
        { "key": "download", "label": i18n("Download") },
        { "key": "upload", "label": i18n("Upload") },
        { "key": "speed", "label": i18n("Speed") }
    ]

    spacing: Kirigami.Units.smallSpacing

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        Kirigami.SearchField {
            id: filterField
            Layout.fillWidth: true
            placeholderText: i18n("Filter host, process, rule…")
            text: root.connectionModel ? root.connectionModel.filterText : ""
            onTextChanged: {
                if (root.connectionModel && root.connectionModel.filterText !== text) {
                    root.connectionModel.filterText = text;
                }
            }
        }

        PlasmaComponents3.ComboBox {
            id: sortBox
            Layout.preferredWidth: Kirigami.Units.gridUnit * 6.2
            textRole: "label"
            valueRole: "key"
            model: root.sortOptions
            currentIndex: {
                if (!root.connectionModel) {
                    return 0;
                }
                for (var i = 0; i < root.sortOptions.length; ++i) {
                    if (root.sortOptions[i].key === root.connectionModel.sortMode) {
                        return i;
                    }
                }
                return 0;
            }
            onActivated: {
                if (root.connectionModel) {
                    root.connectionModel.sortMode = currentValue;
                }
            }
        }
    }

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: Kirigami.Units.gridUnit * 6

        PlasmaComponents3.ScrollView {
            anchors.fill: parent
            visible: connectionList.count > 0
            contentWidth: availableWidth
            QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff

            contentItem: ListView {
                id: connectionList
                clip: true
                spacing: 0
                model: root.connectionModel

                delegate: Item {
                    id: rowItem

                    required property string connectionId
                    required property string host
                    required property string port
                    required property string network
                    required property string inboundType
                    required property string process
                    required property string chains
                    required property string rule
                    required property double upload
                    required property double download
                    required property double uploadSpeed
                    required property double downloadSpeed

                    width: ListView.view.width
                    height: rowContent.implicitHeight + Kirigami.Units.smallSpacing * 2

                    Rectangle {
                        anchors.fill: parent
                        color: rowHover.containsMouse
                            ? Qt.rgba(Kirigami.Theme.textColor.r,
                                      Kirigami.Theme.textColor.g,
                                      Kirigami.Theme.textColor.b,
                                      0.05)
                            : "transparent"
                    }

                    MouseArea {
                        id: rowHover
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.NoButton
                    }

                    ColumnLayout {
                        id: rowContent
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.leftMargin: Kirigami.Units.smallSpacing
                        anchors.rightMargin: Kirigami.Units.smallSpacing
                        spacing: 2

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Kirigami.Units.smallSpacing

                            PlasmaComponents3.Label {
                                Layout.fillWidth: true
                                text: rowItem.port.length > 0
                                    ? rowItem.host + ":" + rowItem.port
                                    : rowItem.host
                                font.weight: Font.Medium
                                elide: Text.ElideRight
                            }

                            Rectangle {
                                visible: protocolLabel.text.length > 0
                                Layout.alignment: Qt.AlignVCenter
                                implicitWidth: protocolLabel.implicitWidth + Kirigami.Units.smallSpacing * 1.5
                                implicitHeight: protocolLabel.implicitHeight + 2
                                radius: height / 2
                                color: Qt.rgba(Kirigami.Theme.textColor.r,
                                               Kirigami.Theme.textColor.g,
                                               Kirigami.Theme.textColor.b,
                                               0.08)

                                PlasmaComponents3.Label {
                                    id: protocolLabel
                                    anchors.centerIn: parent
                                    text: {
                                        var parts = [];
                                        if (rowItem.network.length > 0) {
                                            parts.push(rowItem.network);
                                        }
                                        if (rowItem.inboundType.length > 0) {
                                            parts.push(rowItem.inboundType);
                                        }
                                        return parts.join(" · ");
                                    }
                                    font: Kirigami.Theme.smallFont
                                    opacity: 0.75
                                }
                            }

                            PlasmaComponents3.ToolButton {
                                id: closeButton
                                icon.name: "window-close"
                                display: QQC2.AbstractButton.IconOnly
                                implicitWidth: Kirigami.Units.iconSizes.small + Kirigami.Units.smallSpacing
                                implicitHeight: Kirigami.Units.iconSizes.small + Kirigami.Units.smallSpacing
                                enabled: root.client !== null && root.client.connected
                                onClicked: root.client.closeConnection(rowItem.connectionId)

                                PlasmaComponents3.ToolTip {
                                    text: i18n("Close connection")
                                    visible: closeButton.hovered
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            visible: rowItem.chains.length > 0 || rowItem.process.length > 0
                            spacing: Kirigami.Units.smallSpacing

                            PlasmaComponents3.Label {
                                Layout.fillWidth: true
                                text: rowItem.chains
                                font: Kirigami.Theme.smallFont
                                opacity: 0.72
                                elide: Text.ElideRight
                            }

                            PlasmaComponents3.Label {
                                visible: rowItem.process.length > 0
                                Layout.maximumWidth: rowContent.width * 0.35
                                text: rowItem.process
                                font: Kirigami.Theme.smallFont
                                opacity: 0.6
                                elide: Text.ElideRight
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Kirigami.Units.smallSpacing

                            PlasmaComponents3.Label {
                                Layout.fillWidth: true
                                text: rowItem.rule
                                font: Kirigami.Theme.smallFont
                                opacity: 0.55
                                elide: Text.ElideRight
                            }

                            RowLayout {
                                spacing: 2

                                Kirigami.Icon {
                                    source: "arrow-down-symbolic"
                                    color: root.downloadColor
                                    implicitWidth: 11
                                    implicitHeight: 11
                                    Layout.alignment: Qt.AlignVCenter
                                }

                                PlasmaComponents3.Label {
                                    text: rowItem.downloadSpeed >= 1
                                        ? Format.shortBytes(rowItem.download) + " (" + Format.shortSpeed(rowItem.downloadSpeed) + "/s)"
                                        : Format.shortBytes(rowItem.download)
                                    font: Kirigami.Theme.smallFont
                                    opacity: 0.85
                                }

                                Item {
                                    Layout.preferredWidth: Kirigami.Units.smallSpacing / 2
                                }

                                Kirigami.Icon {
                                    source: "arrow-up-symbolic"
                                    color: root.uploadColor
                                    implicitWidth: 11
                                    implicitHeight: 11
                                    Layout.alignment: Qt.AlignVCenter
                                }

                                PlasmaComponents3.Label {
                                    text: rowItem.uploadSpeed >= 1
                                        ? Format.shortBytes(rowItem.upload) + " (" + Format.shortSpeed(rowItem.uploadSpeed) + "/s)"
                                        : Format.shortBytes(rowItem.upload)
                                    font: Kirigami.Theme.smallFont
                                    opacity: 0.85
                                }
                            }
                        }
                    }

                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        height: 1
                        color: root.hairlineColor
                    }
                }
            }
        }

        PlasmaExtras.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.largeSpacing
            visible: connectionList.count === 0
            iconName: {
                if (!root.client || !root.client.connected) {
                    return "network-disconnect";
                }
                if (root.connectionModel && root.connectionModel.totalCount > 0) {
                    return "edit-find";
                }
                return "network-connect";
            }
            text: {
                if (!root.client || !root.client.connected) {
                    return i18n("Not connected");
                }
                if (root.connectionModel && root.connectionModel.totalCount > 0) {
                    return i18n("No matching connections");
                }
                return i18n("No active connections");
            }
            explanation: {
                if (!root.client || !root.client.connected) {
                    return root.client ? root.client.lastError : "";
                }
                if (root.connectionModel && root.connectionModel.totalCount > 0) {
                    return i18n("Try a different filter.");
                }
                return "";
            }
        }
    }
}
