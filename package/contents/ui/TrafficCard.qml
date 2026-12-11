import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import "format.js" as Format

Rectangle {
    id: card

    property var client: null
    property int chartSeconds: 60

    readonly property color downloadColor: Kirigami.Theme.highlightColor
    readonly property color uploadColor: "#e8a33d"
    readonly property color hairlineColor: Qt.rgba(Kirigami.Theme.textColor.r,
                                                   Kirigami.Theme.textColor.g,
                                                   Kirigami.Theme.textColor.b,
                                                   0.12)

    implicitHeight: content.implicitHeight + Kirigami.Units.largeSpacing * 2

    radius: Math.min(width / 2, Kirigami.Units.cornerRadius)
    color: Qt.rgba(Kirigami.Theme.textColor.r,
                   Kirigami.Theme.textColor.g,
                   Kirigami.Theme.textColor.b,
                   0.055)
    border.width: 1
    border.color: hairlineColor

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: Kirigami.Units.largeSpacing
        spacing: Kirigami.Units.smallSpacing

        RowLayout {
            spacing: Kirigami.Units.largeSpacing

            ColumnLayout {
                spacing: 0

                RowLayout {
                    spacing: Kirigami.Units.smallSpacing / 2

                    Kirigami.Icon {
                        source: "arrow-down-symbolic"
                        color: card.downloadColor
                        implicitWidth: Kirigami.Units.iconSizes.small
                        implicitHeight: Kirigami.Units.iconSizes.small
                        Layout.alignment: Qt.AlignVCenter
                    }
                    Text {
                        text: card.client ? Format.speed(card.client.downloadSpeed) : "0 B/s"
                        font.pixelSize: Kirigami.Theme.defaultFont.pixelSize * 1.35
                        font.weight: Font.DemiBold
                    }
                }
                Text {
                    text: i18n("Download")
                    font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: 0.8
                    opacity: 0.55
                    leftPadding: Kirigami.Units.smallSpacing * 1.6
                }
            }

            ColumnLayout {
                spacing: 0

                RowLayout {
                    spacing: Kirigami.Units.smallSpacing / 2

                    Kirigami.Icon {
                        source: "arrow-up-symbolic"
                        color: card.uploadColor
                        implicitWidth: Kirigami.Units.iconSizes.small
                        implicitHeight: Kirigami.Units.iconSizes.small
                        Layout.alignment: Qt.AlignVCenter
                    }
                    Text {
                        text: card.client ? Format.speed(card.client.uploadSpeed) : "0 B/s"
                        font.pixelSize: Kirigami.Theme.defaultFont.pixelSize * 1.35
                        font.weight: Font.DemiBold
                    }
                }
                Text {
                    text: i18n("Upload")
                    font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: 0.8
                    opacity: 0.55
                    leftPadding: Kirigami.Units.smallSpacing * 1.6
                }
            }

            Item {
                Layout.fillWidth: true
            }
        }

        TrafficChart {
            Layout.fillWidth: true
            Layout.preferredHeight: Kirigami.Units.gridUnit * 4.5
            history: card.client ? card.client.trafficHistory : []
            windowSeconds: card.chartSeconds
            downloadColor: card.downloadColor
            uploadColor: card.uploadColor
        }

        RowLayout {
            spacing: Kirigami.Units.smallSpacing

            Text {
                text: card.chartSeconds < 120
                    ? i18n("%1 s", card.chartSeconds)
                    : i18n("%1 min", Math.round(card.chartSeconds / 60))
                font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                opacity: 0.5
            }
            Item {
                Layout.fillWidth: true
            }
            Text {
                text: i18n("now")
                font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                opacity: 0.5
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.smallSpacing
            implicitHeight: 1
            color: card.hairlineColor
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing / 2

                Text {
                    text: i18n("Today")
                    font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: 0.8
                    opacity: 0.5
                }
                RowLayout {
                    spacing: 2
                    Kirigami.Icon {
                        source: "arrow-down-symbolic"
                        color: card.downloadColor
                        implicitWidth: 12
                        implicitHeight: 12
                        Layout.alignment: Qt.AlignVCenter
                    }
                    Text {
                        text: Format.shortBytes(card.client ? card.client.todayDownload : 0)
                        font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                        font.weight: Font.Medium
                    }
                    Item { Layout.preferredWidth: Kirigami.Units.smallSpacing / 2 }
                    Kirigami.Icon {
                        source: "arrow-up-symbolic"
                        color: card.uploadColor
                        implicitWidth: 12
                        implicitHeight: 12
                        Layout.alignment: Qt.AlignVCenter
                    }
                    Text {
                        text: Format.shortBytes(card.client ? card.client.todayUpload : 0)
                        font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                        font.weight: Font.Medium
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing / 2

                Text {
                    text: i18n("Session")
                    font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: 0.8
                    opacity: 0.5
                }
                RowLayout {
                    spacing: 2
                    Kirigami.Icon {
                        source: "arrow-down-symbolic"
                        color: card.downloadColor
                        implicitWidth: 12
                        implicitHeight: 12
                        Layout.alignment: Qt.AlignVCenter
                    }
                    Text {
                        text: Format.shortBytes(card.client ? card.client.sessionDownload : 0)
                        font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                        font.weight: Font.Medium
                    }
                    Item { Layout.preferredWidth: Kirigami.Units.smallSpacing / 2 }
                    Kirigami.Icon {
                        source: "arrow-up-symbolic"
                        color: card.uploadColor
                        implicitWidth: 12
                        implicitHeight: 12
                        Layout.alignment: Qt.AlignVCenter
                    }
                    Text {
                        text: Format.shortBytes(card.client ? card.client.sessionUpload : 0)
                        font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                        font.weight: Font.Medium
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing / 2

                Text {
                    text: i18n("Active")
                    font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: 0.8
                    opacity: 0.5
                }
                Text {
                    text: card.client ? card.client.connectionCount : 0
                    font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                    font.weight: Font.Medium
                }
            }
        }
    }
}
