import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents3
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid

import "format.js" as Format

PlasmaExtras.Representation {
    id: root

    property var client: null
    property int chartSeconds: 60
    property string activeTab: "proxies"

    readonly property var activeGroup: {
        if (!client) {
            return null;
        }
        var groups = client.proxyGroups;
        if (!groups || groups.length === 0) {
            return null;
        }
        var saved = Plasmoid.configuration
            ? String(Plasmoid.configuration.selectedGroup)
            : "";
        for (var i = 0; i < groups.length; ++i) {
            if (groups[i].name === saved) {
                return groups[i];
            }
        }
        return groups[0];
    }

    readonly property string statusText: {
        if (!client) {
            return i18n("Not connected");
        }
        if (!client.connected) {
            return client.lastError.length > 0 ? client.lastError : i18n("Not connected");
        }
        var parts = [];
        if (client.version.length > 0) {
            parts.push(client.coreName + " " + client.version);
        }
        parts.push(i18np("%1 connection", "%1 connections", client.connectionCount));
        return parts.join(" · ");
    }

    Layout.preferredWidth: Kirigami.Units.gridUnit * 22
    Layout.preferredHeight: Kirigami.Units.gridUnit * 32
    Layout.minimumWidth: Kirigami.Units.gridUnit * 18
    Layout.minimumHeight: Kirigami.Units.gridUnit * 29

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Kirigami.Units.largeSpacing
        spacing: Kirigami.Units.smallSpacing

        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            Kirigami.Icon {
                source: root.client && root.client.connected
                    ? "network-vpn"
                    : "network-disconnect"
                implicitWidth: Kirigami.Units.iconSizes.medium
                implicitHeight: Kirigami.Units.iconSizes.medium
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                PlasmaComponents3.Label {
                    text: i18n("Ksingbox")
                    font.weight: Font.DemiBold
                }

                RowLayout {
                    spacing: Kirigami.Units.smallSpacing / 2

                    Rectangle {
                        Layout.alignment: Qt.AlignVCenter
                        implicitWidth: 6
                        implicitHeight: 6
                        radius: width / 2
                        color: root.client && root.client.connected
                            ? Kirigami.Theme.positiveTextColor
                            : (root.client && root.client.lastError.length > 0
                                ? Kirigami.Theme.negativeTextColor
                                : Kirigami.Theme.neutralTextColor)
                    }

                    PlasmaComponents3.Label {
                        Layout.fillWidth: true
                        text: root.statusText
                        font: Kirigami.Theme.smallFont
                        opacity: 0.7
                        elide: Text.ElideRight
                    }
                }
            }

            PlasmaComponents3.ToolButton {
                id: refreshButton
                icon.name: "view-refresh"
                enabled: root.client !== null
                onClicked: {
                    root.client.refresh();
                    if (root.activeGroup) {
                        root.client.testGroupDelay(root.activeGroup.name);
                    }
                }

                PlasmaComponents3.ToolTip {
                    text: i18n("Refresh data and test proxy latency")
                    visible: refreshButton.hovered
                }
            }

            PlasmaComponents3.ToolButton {
                id: configureButton
                icon.name: "configure"
                onClicked: {
                    var action = Plasmoid.internalAction("configure");
                    if (action) {
                        action.trigger();
                    }
                }

                PlasmaComponents3.ToolTip {
                    text: i18n("Configure the applet")
                    visible: configureButton.hovered
                }
            }
        }

        TrafficCard {
            Layout.fillWidth: true
            client: root.client
            chartSeconds: root.chartSeconds
        }

        RowLayout {
            Layout.fillWidth: true
            visible: root.client !== null && root.client.actionError.length > 0
            spacing: Kirigami.Units.smallSpacing

            Kirigami.Icon {
                source: "dialog-warning-symbolic"
                color: Kirigami.Theme.negativeTextColor
                implicitWidth: Kirigami.Units.iconSizes.small
                implicitHeight: Kirigami.Units.iconSizes.small
                Layout.alignment: Qt.AlignVCenter
            }

            PlasmaComponents3.Label {
                Layout.fillWidth: true
                text: root.client ? root.client.actionError : ""
                color: Kirigami.Theme.negativeTextColor
                font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                elide: Text.ElideRight
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.smallSpacing
            spacing: Kirigami.Units.smallSpacing

            Rectangle {
                id: proxiesTab
                readonly property bool selected: root.activeTab === "proxies"

                implicitHeight: Kirigami.Units.gridUnit * 1.6
                implicitWidth: proxiesTabLabel.implicitWidth + Kirigami.Units.largeSpacing * 1.4
                radius: height / 2
                color: selected
                    ? Kirigami.Theme.highlightColor
                    : Qt.rgba(Kirigami.Theme.textColor.r,
                              Kirigami.Theme.textColor.g,
                              Kirigami.Theme.textColor.b,
                              proxiesTabHover.containsMouse ? 0.12 : 0.06)
                border.width: 1
                border.color: selected
                    ? "transparent"
                    : Qt.rgba(Kirigami.Theme.textColor.r,
                              Kirigami.Theme.textColor.g,
                              Kirigami.Theme.textColor.b,
                              0.12)

                PlasmaComponents3.Label {
                    id: proxiesTabLabel
                    anchors.centerIn: parent
                    text: i18n("Proxies")
                    color: proxiesTab.selected
                        ? Kirigami.Theme.highlightedTextColor
                        : Kirigami.Theme.textColor
                    font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                    font.weight: proxiesTab.selected ? Font.DemiBold : Font.Normal
                }

                MouseArea {
                    id: proxiesTabHover
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.activeTab = "proxies"
                }
            }

            Rectangle {
                id: connectionsTab
                readonly property bool selected: root.activeTab === "connections"

                implicitHeight: Kirigami.Units.gridUnit * 1.6
                implicitWidth: connectionsTabLabel.implicitWidth + Kirigami.Units.largeSpacing * 1.4
                radius: height / 2
                color: selected
                    ? Kirigami.Theme.highlightColor
                    : Qt.rgba(Kirigami.Theme.textColor.r,
                              Kirigami.Theme.textColor.g,
                              Kirigami.Theme.textColor.b,
                              connectionsTabHover.containsMouse ? 0.12 : 0.06)
                border.width: 1
                border.color: selected
                    ? "transparent"
                    : Qt.rgba(Kirigami.Theme.textColor.r,
                              Kirigami.Theme.textColor.g,
                              Kirigami.Theme.textColor.b,
                              0.12)

                PlasmaComponents3.Label {
                    id: connectionsTabLabel
                    anchors.centerIn: parent
                    text: root.client && root.client.connectionCount > 0
                        ? i18n("Connections (%1)", root.client.connectionCount)
                        : i18n("Connections")
                    color: connectionsTab.selected
                        ? Kirigami.Theme.highlightedTextColor
                        : Kirigami.Theme.textColor
                    font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                    font.weight: connectionsTab.selected ? Font.DemiBold : Font.Normal
                }

                MouseArea {
                    id: connectionsTabHover
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.activeTab = "connections"
                }
            }

            PlasmaComponents3.Label {
                visible: root.activeTab === "proxies" && text.length > 0
                text: root.activeGroup && root.activeGroup.type !== "Selector"
                    ? i18n("automatic")
                    : ""
                font: Kirigami.Theme.smallFont
                opacity: 0.55
            }

            Item {
                Layout.fillWidth: true
            }

            Item {
                visible: root.activeTab === "proxies"
                implicitWidth: proxiesRefreshButton.implicitWidth
                implicitHeight: proxiesRefreshButton.implicitHeight

                PlasmaComponents3.ToolButton {
                    id: proxiesRefreshButton
                    anchors.fill: parent
                    visible: !root.client || !root.client.delayTesting
                    icon.name: "view-refresh"
                    enabled: root.client !== null && root.client.connected && !root.client.delayTesting
                    onClicked: {
                        if (root.activeGroup) {
                            root.client.testGroupDelay(root.activeGroup.name);
                        } else {
                            root.client.refreshProxies();
                        }
                    }

                    PlasmaComponents3.ToolTip {
                        text: i18n("Test proxy latency")
                        visible: proxiesRefreshButton.hovered
                    }
                }

                PlasmaComponents3.BusyIndicator {
                    anchors.centerIn: parent
                    width: Kirigami.Units.iconSizes.smallMedium
                    height: Kirigami.Units.iconSizes.smallMedium
                    visible: root.client !== null && root.client.delayTesting
                    running: visible
                }
            }

            PlasmaComponents3.ToolButton {
                id: closeAllConnectionsButton
                visible: root.activeTab === "connections"
                icon.name: "window-close"
                enabled: root.client !== null && root.client.connected && root.client.connectionCount > 0
                onClicked: root.client.closeAllConnections()

                PlasmaComponents3.ToolTip {
                    text: i18n("Close all connections")
                    visible: closeAllConnectionsButton.hovered
                }
            }
        }

        ListView {
            id: groupList
            visible: root.activeTab === "proxies"
            Layout.fillWidth: true
            Layout.preferredHeight: Kirigami.Units.gridUnit * 1.7
            clip: true
            orientation: ListView.Horizontal
            spacing: Kirigami.Units.smallSpacing
            boundsBehavior: Flickable.StopAtBounds
            model: root.client ? root.client.proxyGroups : []

            delegate: Rectangle {
                id: groupPill
                readonly property bool selected: root.activeGroup !== null
                    && modelData.name === root.activeGroup.name

                height: groupList.height
                width: Math.min(Kirigami.Units.gridUnit * 12,
                                groupPillLabel.implicitWidth + Kirigami.Units.largeSpacing * 1.5)
                radius: height / 2
                color: selected
                    ? Kirigami.Theme.highlightColor
                    : Qt.rgba(Kirigami.Theme.textColor.r,
                              Kirigami.Theme.textColor.g,
                              Kirigami.Theme.textColor.b,
                              hoverArea.containsMouse ? 0.12 : 0.06)
                border.width: 1
                border.color: selected
                    ? "transparent"
                    : Qt.rgba(Kirigami.Theme.textColor.r,
                              Kirigami.Theme.textColor.g,
                              Kirigami.Theme.textColor.b,
                              0.12)

                PlasmaComponents3.Label {
                    id: groupPillLabel
                    anchors.centerIn: parent
                    width: Math.min(implicitWidth, parent.width - Kirigami.Units.largeSpacing)
                    text: modelData.name
                    color: groupPill.selected
                        ? Kirigami.Theme.highlightedTextColor
                        : Kirigami.Theme.textColor
                    font: Kirigami.Theme.smallFont
                    elide: Text.ElideRight
                }

                MouseArea {
                    id: hoverArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (Plasmoid.configuration) {
                            Plasmoid.configuration.selectedGroup = modelData.name;
                        }
                    }
                }
            }
        }

        Item {
            visible: root.activeTab === "proxies"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: Kirigami.Units.gridUnit * 6

            PlasmaComponents3.ScrollView {
                anchors.fill: parent
                visible: nodeList.count > 0
                contentWidth: availableWidth
                QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff

                contentItem: ListView {
                    id: nodeList
                    clip: true
                    spacing: 0
                    model: root.activeGroup ? root.activeGroup.nodes : []

                    delegate: PlasmaComponents3.ItemDelegate {
                        id: nodeDelegate
                        readonly property color latencyColor: {
                            if (!modelData || modelData.delay <= 0) {
                                return Kirigami.Theme.neutralTextColor;
                            }
                            if (modelData.delay < 300) {
                                return Kirigami.Theme.positiveTextColor;
                            }
                            if (modelData.delay < 700) {
                                return Kirigami.Theme.neutralTextColor;
                            }
                            return Kirigami.Theme.negativeTextColor;
                        }

                        width: ListView.view.width
                        highlighted: modelData.selected === true
                        enabled: root.client !== null && root.client.connected
                            && root.activeGroup !== null && root.activeGroup.type === "Selector"

                        onClicked: {
                            if (root.activeGroup) {
                                if (Plasmoid.configuration) {
                                    Plasmoid.configuration.selectedGroup = root.activeGroup.name;
                                }
                                root.client.selectProxy(root.activeGroup.name, modelData.name);
                            }
                        }

                        contentItem: RowLayout {
                            spacing: Kirigami.Units.smallSpacing

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 0

                                PlasmaComponents3.Label {
                                    Layout.fillWidth: true
                                    text: modelData.name
                                    elide: Text.ElideRight
                                    font.weight: modelData.selected ? Font.Medium : Font.Normal
                                }

                                PlasmaComponents3.Label {
                                    visible: text.length > 0
                                    text: modelData.type
                                    font: Kirigami.Theme.smallFont
                                    opacity: 0.55
                                }
                            }

                            Rectangle {
                                Layout.alignment: Qt.AlignVCenter
                                implicitWidth: latencyLabel.implicitWidth + Kirigami.Units.smallSpacing * 2
                                implicitHeight: latencyLabel.implicitHeight + Kirigami.Units.smallSpacing
                                radius: height / 2
                                color: Qt.rgba(nodeDelegate.latencyColor.r,
                                               nodeDelegate.latencyColor.g,
                                               nodeDelegate.latencyColor.b,
                                               0.14)

                                PlasmaComponents3.Label {
                                    id: latencyLabel
                                    anchors.centerIn: parent
                                    text: modelData.delay > 0 ? i18n("%1 ms", modelData.delay) : "—"
                                    color: nodeDelegate.latencyColor
                                    font: Kirigami.Theme.smallFont
                                }
                            }
                        }
                    }
                }
            }

            PlasmaExtras.PlaceholderMessage {
                anchors.centerIn: parent
                width: parent.width - Kirigami.Units.largeSpacing
                visible: nodeList.count === 0
                iconName: root.client && root.client.connected ? "network-vpn" : "network-disconnect"
                text: {
                    if (!root.client || !root.client.connected) {
                        return i18n("Not connected");
                    }
                    if (!root.activeGroup) {
                        return i18n("No proxy groups");
                    }
                    return i18n("No nodes in this group");
                }
                explanation: {
                    if (!root.client || !root.client.connected) {
                        return root.client ? root.client.lastError : "";
                    }
                    if (!root.activeGroup) {
                        return i18n("The API did not report any selector groups.");
                    }
                    return "";
                }
            }
        }

        ConnectionsView {
            visible: root.activeTab === "connections"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: Kirigami.Units.gridUnit * 6
            client: root.client
        }
    }
}
