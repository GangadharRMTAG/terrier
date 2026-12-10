/**
 * @file      qml/Components/ActionBar.qml
 * @brief     Top action bar emitting navigation, settings, and favorite actions.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import Terrier

Item {
    id: root

    /** @brief Whether the navigation menu is open. */
    property bool menuOpen: false
    /** @brief Highlights the settings button while the settings menu is open. */
    property bool settingsActive: false
    /** @brief Highlights the favorites button while the favorites panel is open. */
    property bool favoritesActive: false

    /** @brief Emitted when the settings (gear) button is clicked. */
    signal settingsClicked()
    /** @brief Emitted when the favorites (star) button is clicked. */
    signal starClicked()

    height: 68
    width: parent ? parent.width : 480

    Rectangle {
        anchors.fill: parent
        color: Styles.theme.pageBackground
    }

    Row {
        anchors {
            right: parent.right
            rightMargin: Styles.theme.scaleWidth(8)
            verticalCenter: parent.verticalCenter
        }
        spacing: Styles.theme.scaleWidth(4)

        Rectangle {
            color: root.settingsActive ? Styles.theme.burgerMenuBackgrondColor : Styles.color.transparent
            width: Styles.theme.scaleWidth(48)
            height: Styles.theme.scaleHeight(56)
            radius: Styles.theme.scaleHeight(4)

            AppText {
                anchors.centerIn: parent
                text: Styles.icons.gear
                color:Styles.theme.darkShade
                font{pixelSize: Styles.theme.liveWindowHeight * 0.0509; family: Styles.font.awesome_6_pro_regular}
            }

            MouseArea {
                anchors.fill: parent
                onClicked: root.settingsClicked()
            }
        }

        Rectangle {
            color: root.favoritesActive ? Styles.theme.burgerMenuBackgrondColor : Styles.color.transparent
            width: Styles.theme.scaleWidth(48)
            height: Styles.theme.scaleHeight(56)
            radius: Styles.theme.scaleHeight(4)

            AppText {
                anchors.centerIn: parent
                text: Styles.icons.star
                color: Styles.theme.darkShade
                font{pixelSize: Styles.theme.liveWindowHeight * 0.0509; family: Styles.font.awesome_6_pro_regular}
            }

            MouseArea {
                anchors.fill: parent
                onClicked: root.starClicked()
            }
        }
    }
}
