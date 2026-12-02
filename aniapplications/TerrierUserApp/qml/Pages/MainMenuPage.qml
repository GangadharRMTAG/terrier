/**
 * @file      qml/Pages/MainMenuPage.qml
 * @brief     Main navigation menu page.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import Terrier

Item {
    id: root
    objectName: "MainMenuPage"

    /** @brief Page title. */
    property string title: qsTr("Menu")
    /** @brief Menu identifier. */
    property string menuType : "MainMenu"
    /** @brief MainApp instance used to navigate and close the menu. */
    property var mainApp: null

    /** @brief Emitted when "Equipment Settings" is chosen. */
    signal equipmentSettingsClicked()
    /** @brief Emitted when "Favorite Configurations" is chosen. */
    signal favoriteConfigurationsClicked()

    Rectangle {
        anchors.fill: parent
        color: Styles.theme.burgerMenuBackgrond
    }

    Column {
        anchors.fill: parent
        spacing: 0

        Repeater {
            model: [
                {
                    title: "Inspection Settings",
                    icon: Styles.icons.notes
                },
                {
                    title: "Equipment Settings",
                    icon: Styles.icons.target
                },
                {
                    title: "Favorite Configurations",
                    icon: Styles.icons.chartline
                }
            ]

            delegate: FlatButton {
                id: menuButton
                required property var modelData
                required property int index

                width: parent.width
                height: Styles.theme.scaleHeight(44)

                label: modelData.title

                showIcon: true
                labelImg: modelData.icon

                isArrow: true
                iconName: Styles.icons.rightArrow

                isSection: true

                onClicked: {
                    if (index === 0) {
                        root.mainApp.pageManager.pushAction("INME")
                        mainApp.navMenuOpen = false

                    }
                    else if (index === 1) {
                        root.equipmentSettingsClicked()
                    }
                    else if (index === 2) {
                        root.favoriteConfigurationsClicked()
                    }
                }
            }
        }
    }
}
