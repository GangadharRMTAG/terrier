/**
 * @file      qml/Components/PushButton.qml
 * @brief     Rectangular push button with pressed state and optional image.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import Terrier



Rectangle {
    id: pushButton

    // To enable/disable this object, we need to reference an external
    // function to determine if this object should be read-only.  By default,
    // this is handled in the "session" object.  If this isn't defined,
    // then false is assumed.  If it is defined, then use this object's name
    // as the parameter to determine if this object should be disabled.
    /** @brief Read-only state looked up from an optional external @c session object by objectName. */
    property bool isReadOnly: (typeof session !== "undefined"
                               ? session.isReadOnly(objectName)
                               : false)

    /** @brief Button text. */
    property alias text: buttonLabel.text
    /** @brief Font of the button text. */
    property alias font: buttonLabel.font
    /** @brief Horizontal alignment of the text. */
    property alias horizontalAlignment: buttonLabel.horizontalAlignment
    /** @brief Vertical alignment of the text. */
    property alias verticalAlignment: buttonLabel.verticalAlignment
    /** @brief Shows the selected state. */
    property bool  isSelected: false
    /** @c true while pressed, and briefly after release for visual feedback. */
    readonly property bool pressed: mouse.pressed || pressedTimer.running
    /** @brief Extends the clickable area beyond the button by this margin. */
    property int mouseMargin: 0
    /** @brief Shows imageSource instead of the text. */
    property bool isImageButton: false
    /** @brief Image shown when isImageButton is @c true. */
    property alias imageSource: buttonImage.source

    /** @brief Emitted when the button is clicked. */
    signal clicked()

    activeFocusOnTab: true
    opacity: pushButton.isReadOnly
             ? .3
             : enabled ? (pressed ? .8 : 1) : .5
    color: isImageButton ? "transparent" :Styles.color.flatRect

    width: buttonLabel.contentWidth + buttonLabel.contentHeight
    height: buttonLabel.contentHeight * 1.5
    focus: true
    border.color: activeFocus  ? Styles.theme.shade : "transparent"
    border.width: 3

    AppText {
        id: buttonLabel
        anchors { fill: parent }
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        font.bold: true
        visible: !pushButton.isImageButton
        color: Styles.color.textLight
    }

    AppImage {
        id: buttonImage
        anchors.centerIn: parent
        anchors.fill: parent
        color: Styles.theme.darkShade
        visible: pushButton.isImageButton
        source: ""
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        anchors.topMargin: pushButton.mouseMargin
        anchors.bottomMargin: pushButton.mouseMargin
        anchors.leftMargin: 0
        anchors.rightMargin: 0
        Connections {
            function onClicked() {

                pushButton.clicked()
            }
        }
    }

    Timer {
        id: pressedTimer
        interval: 500
    }
}
