import QtQuick
import QtQuick.Layouts

import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents3
import org.kde.plasma.extras as PlasmaExtras

KCM.SimpleKCM {
    property alias cfg_apiUrl: addressField.text
    property alias cfg_secret: secretField.text
    property alias cfg_compactChart: compactChartSwitch.checked
    property int cfg_chartSeconds

    onCfg_chartSecondsChanged: {
        if (cfg_chartSeconds !== 30 && cfg_chartSeconds !== 60
                && cfg_chartSeconds !== 120 && cfg_chartSeconds !== 300) {
            cfg_chartSeconds = 60;
        }
    }

    Kirigami.FormLayout {
        PlasmaComponents3.TextField {
            id: addressField
            Kirigami.FormData.label: i18n("API address:")
            placeholderText: i18n("http://127.0.0.1:9090")
            Layout.preferredWidth: Kirigami.Units.gridUnit * 18
        }

        PlasmaExtras.PasswordField {
            id: secretField
            Kirigami.FormData.label: i18n("API secret:")
            Layout.preferredWidth: Kirigami.Units.gridUnit * 18
        }

        PlasmaComponents3.Label {
            text: i18n("Address of the external controller of mihomo or another Clash-compatible core. Leave the secret empty when the API has no authentication.")
            font: Kirigami.Theme.smallFont
            opacity: 0.75
            Layout.maximumWidth: Kirigami.Units.gridUnit * 18
            wrapMode: Text.WordWrap
        }

        PlasmaComponents3.ComboBox {
            id: chartWindowBox
            Kirigami.FormData.label: i18n("Chart window:")
            Layout.preferredWidth: Kirigami.Units.gridUnit * 12
            textRole: "text"
            valueRole: "value"
            model: [
                { "text": i18n("30 seconds"), "value": 30 },
                { "text": i18n("60 seconds"), "value": 60 },
                { "text": i18n("2 minutes"), "value": 120 },
                { "text": i18n("5 minutes"), "value": 300 }
            ]
            currentIndex: Math.max(0, indexOfValue(cfg_chartSeconds))
            onActivated: cfg_chartSeconds = currentValue
        }

        PlasmaComponents3.Switch {
            id: compactChartSwitch
            Kirigami.FormData.label: i18n("Panel view:")
            text: i18n("Show live chart")
        }
    }
}
