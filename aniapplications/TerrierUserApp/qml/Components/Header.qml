/**
 * @file      qml/Components/Header.qml
 * @brief     Page header with back and close actions and a centred title.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.Layouts
import Terrier

Rectangle {
    id: root

    /** @brief Title text shown in the centre. */
    property string title: ""
    /** @brief Optional icon glyph shown before the title. */
    property string titleIcon: ""
    /** @brief Background colour of the header. */
    property color backgroundColor: Styles.color.white
    /** @brief Colour of the title and buttons. */
    property color textColor: Styles.color.textDark

    /** @brief Emitted when the back button is clicked. */
    signal backClicked()
    /** @brief Emitted when the close button is clicked. */
    signal closeClicked()

    width: parent.width
    height: Styles.theme.scaleHeight(44)
    color: backgroundColor

    RowLayout {
        id: headerRow
        anchors.fill: parent
        spacing: 0

        Item {
            Layout.preferredWidth: Styles.theme.scaleWidth(55)
            Layout.fillHeight: true
            AppText {
                anchors.centerIn: parent
                text: Styles.icons.lessthan
                color: root.textColor
                font.pixelSize: 32
                MouseArea {
                    anchors.fill: parent
                    onClicked: root.backClicked()
                }
            }
        }

        AppText {
            Layout.fillWidth: true
            Layout.fillHeight: true
            text: root.titleIcon.length > 0 ? root.titleIcon + "  " + root.title : root.title
            color: root.textColor
            font.pixelSize: Styles.fontSize.small
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        Item {
            Layout.preferredWidth: Styles.theme.scaleWidth(55)
            Layout.fillHeight: true
            AppText {
                anchors.centerIn: parent
                text: Styles.icons.crossmark
                color: root.textColor
                font {
                    family: Styles.font.awesome_6_pro_regular
                    pixelSize: 18
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: root.closeClicked()
                }
            }
        }
    }

    Rectangle {
        width: parent.width
        height: 1
        color: Styles.color.dividerGray
        anchors.bottom: parent.bottom
    }
}
