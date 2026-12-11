import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

import "../code"

import "format.js" as Format

PlasmoidItem {
    id: root

    readonly property bool planar: Plasmoid.formFactor === PlasmaCore.Types.Planar

    Plasmoid.title: i18n("Ksingbox")
    Plasmoid.icon: clashClient.connected ? "network-vpn" : "network-disconnect"
    Plasmoid.status: clashClient.connected
        ? PlasmaCore.Types.ActiveStatus
        : PlasmaCore.Types.PassiveStatus

    preferredRepresentation: root.planar ? root.fullRepresentation : null
    switchWidth: Kirigami.Units.gridUnit * 9
    switchHeight: Kirigami.Units.gridUnit * 6

    toolTipMainText: i18n("Ksingbox")
    toolTipSubText: {
        if (!clashClient.connected) {
            return clashClient.lastError.length > 0 ? clashClient.lastError : i18n("Not connected");
        }
        return i18n("Down %1 · Up %2 · %3",
                    Format.speed(clashClient.downloadSpeed),
                    Format.speed(clashClient.uploadSpeed),
                    i18np("%1 connection", "%1 connections", clashClient.connectionCount));
    }

    ClashClient {
        id: clashClient
        apiUrl: Plasmoid.configuration.apiUrl
        secret: Plasmoid.configuration.secret
        usageId: Plasmoid.configuration.usageId
        active: root.expanded || root.planar
    }

    compactRepresentation: CompactRepresentation {
        plasmoidItem: root
        client: clashClient
        showChart: Plasmoid.configuration.compactChart
    }

    fullRepresentation: FullRepresentation {
        client: clashClient
        chartSeconds: Plasmoid.configuration.chartSeconds
    }

    PlasmaCore.Action {
        id: refreshAction
        text: i18n("Refresh")
        icon.name: "view-refresh"
        onTriggered: clashClient.refresh()
    }

    PlasmaCore.Action {
        id: resetUsageAction
        text: i18n("Reset traffic counters")
        icon.name: "edit-clear-history"
        onTriggered: clashClient.resetTodayUsage()
    }

    Plasmoid.contextualActions: [
        refreshAction,
        resetUsageAction
    ]

    Component.onCompleted: {
        if (Plasmoid.configuration.usageId === "") {
            Plasmoid.configuration.usageId = "i" + Date.now().toString(36)
                + Math.random().toString(36).substring(2, 8);
            clashClient.usageId = Plasmoid.configuration.usageId;
        }
    }
}
