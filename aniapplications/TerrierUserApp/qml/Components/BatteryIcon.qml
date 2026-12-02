/**
 * @file      qml/Components/BatteryIcon.qml
 * @brief     Battery icon whose appearance reflects the supplied charge level.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import Terrier

Item {
    id: root

    /** @brief Battery charge level in percent. */
    property real percentage: 100

    /** @brief Charge level clamped to 0..100. */
    property real clampedPercent: Math.max(0, Math.min(100, root.percentage))
    /** @brief Fill colour; turns to the error colour at 15 % or less. */
    property color fillColor: clampedPercent <= 15 ? Styles.color.errorColor
                           : clampedPercent <= 30 ? Styles.color.amber
                           : Styles.color.mediumSeaGreen
    /** @brief Colour of the battery outline and tip. */
    property color outlineColor: Styles.theme.darkShade

    width: height * 2.1
    height: 16

    Rectangle {
        id: body
        anchors {
            left: parent.left
            top: parent.top
            bottom: parent.bottom
            right: tip.left
            rightMargin: 1
        }
        radius: 2
        color: Styles.color.transparent
        border.color: root.outlineColor
        border.width: 1.5

        Rectangle {
            id: fill
            anchors {
                left: parent.left
                top: parent.top
                bottom: parent.bottom
                margins: 2.5
            }
            width: Math.max(0, (parent.width - 5) * (root.clampedPercent / 100.0))
            radius: 1
            color: root.fillColor

            Behavior on width { NumberAnimation { duration: 200 } }
            Behavior on color { ColorAnimation { duration: 200 } }
        }
    }

    Rectangle {
        id: tip
        anchors {
            right: parent.right
            verticalCenter: parent.verticalCenter
        }
        width: Math.max(2, parent.height * 0.18)
        height: parent.height * 0.45
        radius: 1
        color: root.outlineColor
    }
}
