/**
 * @file      qml/Components/StatusBar.qml
 * @brief     Status bar showing application identity and device-status indicators.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import Terrier

Item {
    id: root

    /** @brief Product name shown in the status bar. */
    property string brandName: "Terrier"
    /** @brief Battery level shown by the battery icon. */
    property real batteryPercentage: 100
    /** @brief Shows the Bluetooth indicator when @c true. */
    property bool bluetoothOn: true
    /** @brief Shows the Wi-Fi indicator when @c true. */
    property bool wifiOn: true
    /** @brief Shows the muted-notification indicator when @c true. */
    property bool notificationsMuted: true

    /** @brief Shows the hamburger (menu) button. */
    property bool burgerVisible: true

    /** @brief Emitted when the hamburger (menu) button is clicked. */
    signal burgerClicked()

    height: Styles.theme.scaleHeight(32)
    width: parent.width

    Rectangle {
        anchors.fill: parent
        color: Styles.theme.cardBackgroundColor
    }

    Rectangle {
        id: burgerBtn
        color: Styles.color.transparent
        width: Styles.theme.scaleWidth(32)
        height: parent.height
        anchors.left: parent.left
        border.color: Styles.color.transparent
        visible: root.burgerVisible

        Column {
            anchors.centerIn: parent

            width: Styles.theme.scaleWidth(15)
            height: Styles.theme.scaleHeight(18)
            spacing: Styles.theme.scaleHeight(3)
            Repeater {
                model: 3
                Rectangle {
                    color: Styles.theme.darkShade
                    width: Styles.theme.scaleWidth(15)
                    height: Styles.theme.scaleHeight(2)
                    radius: Styles.theme.scaleHeight(2)
                }
            }
        }
        MouseArea {
            anchors.fill: parent

            onClicked: {
                root.burgerClicked()
            }
        }
    }

    AppText {
        anchors {
            left: burgerBtn.right
            leftMargin: Styles.theme.scaleWidth(12)
            verticalCenter: parent.verticalCenter
        }
        text: root.brandName
        color: Styles.theme.darkShade
        font.pixelSize: Styles.fontSize.md
    }

    Row {
        id:containerid
        anchors {
            right: parent.right
            rightMargin: Styles.theme.scaleWidth(12)
            verticalCenter: parent.verticalCenter
        }
        spacing: Styles.theme.scaleWidth(14)

        AppText {
            text: Styles.icons.bluetooth
            visible: AppInterface.analysis.bluetoothEnabled
            color: Styles.theme.darkShade
            font.pixelSize: Styles.fontSize.small
            font.family: Styles.font.awesome_6_pro_regular
            anchors.verticalCenter: parent.verticalCenter
        }

        AppText {
            text: AppInterface.analysis.muteEnabled ? Styles.icons.notification : ""
            color: Styles.theme.darkShade
            font.pixelSize: Styles.fontSize.small
            font.family: Styles.font.awesome_6_pro_regular
            anchors.verticalCenter: parent.verticalCenter
        }

        AppText {
            text: Styles.icons.wifi
            visible: AppInterface.analysis.wifiEnabled
            color: Styles.theme.darkShade
            font.pixelSize: Styles.fontSize.small
            font.family: Styles.font.awesome_6_pro_regular
            anchors.verticalCenter: parent.verticalCenter
        }

        BatteryIcon {
            width: Styles.theme.scaleWidth(21)
            height: Styles.theme.scaleHeight(9)
            percentage: root.batteryPercentage
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    Rectangle {
       id: separatorLine
       width: parent.width
       height: 1
       color:Styles.color.disabledGray
       anchors.top:containerid.bottom
       anchors.topMargin: 5
    }
}
