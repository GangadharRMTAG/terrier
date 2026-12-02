/**
 * @file      qml/Pages/ThemePage.qml
 * @brief     Settings page to switch between light and dark themes.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.Controls
import Terrier

Page {
    id: themePage
    objectName: "ThemePage"
    title: qsTr("Theme")
    background: Rectangle {
       anchors.fill: parent
       color: Styles.theme.pageBackground
    }

    /** @brief Whether the dark theme is selected. */
    property bool isDarkMode: false


    Column {
        anchors.fill: parent
        spacing: Styles.item.spacing

        // =========================
        // HEADER
        // =========================

        Header {
            id: header
            width: parent.width
            title: qsTr("Theme")
            titleIcon: Styles.icons.target
            backgroundColor: Styles.theme.burgerMenuBackgrond
            textColor: Styles.color.textDark
            onBackClicked: {
                mainApp.pageManager.popAction()
            }
            onCloseClicked: {
                mainApp.pageManager.popAction()
            }
        }

       // =========================
        // LIGHT / DARK MODE TOGGLE
        // =========================

        Row {
            anchors {
                left: parent.left
                right: parent.right
                leftMargin: Styles.theme.scaleWidth(40)
                rightMargin: Styles.theme.scaleWidth(40)
            }
            spacing: Styles.theme.scaleWidth(15)

            Button {
                width: (parent.width - parent.spacing) / 2
                height: Styles.theme.scaleHeight(44)
                text: qsTr("Light")

                background: Rectangle {
                    radius: 4
                    color: Styles.color.lightModeRect
                    border.color: Styles.theme.darkShade
                    border.width: 1
                }

                contentItem: AppText {
                     text: qsTr("Light")
                     color: Styles.color.textColor
                     horizontalAlignment: Text.AlignHCenter
                     verticalAlignment: Text.AlignVCenter
                }

                onClicked: {
                    Styles.theme.changeMode(false)
                }
            }

            Button {
               width: (parent.width - parent.spacing) / 2
               height: Styles.theme.scaleHeight(44)
               text: qsTr("Dark")

               background: Rectangle {
                    radius: 4
                    color:  Styles.color.darkModeRect
                    border.color: Styles.theme.darkShade
                    border.width: 1
                }

               contentItem: AppText {
                    text: qsTr("Dark")
                    color: Styles.color.textColorDarkMode
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                onClicked: {
                     Styles.theme.changeMode(true)
                }
            }
        }
    }
}
