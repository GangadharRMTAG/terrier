/**
 * @file      qml/Components/FlatButton.qml
 * @brief     Flat list-row button with optional icon, label, and arrow.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import Terrier


Rectangle {
    id: flatRect
    width: parent ? parent.width : 0
    height: autoHeight ? idSetting.height + Styles.item.leftMargin : Styles.size.listItemHeight

    /** @brief Main text of the button. */
    property string label: "" // Text of the Flat Button
    /** @brief Secondary text shown under the label. */
    property string subLabel: ""
    /** @brief Shows the selected (highlighted) state. */
    property bool isSelected: false
    /** @c true for the last row of a list (hides the bottom separator). */
    property bool isLast: false
    /** @brief Shows the trailing arrow / action icon. */
    property alias isArrow: idAction.visible
    /** @brief Colour of the trailing action icon. */
    property var actionBtnColor: Styles.theme.darkShade
    /** @brief Grows the button to fit multi-line text. */
    property bool autoHeight: false
    /** @brief The label text item, for styling from outside. */
    property alias labelControl: idSetting

    /** @brief Optional icon glyph shown before the label. */
    property string labelImg: ""
    /** @brief Marks the row as the currently connected network. */
    property bool isCurrentNetwork: false
    /** @brief Emitted when the button is clicked (not while disabled). */
    signal clicked()
    /** @c true while the button is pressed. */
    property alias isPressed: idMouse.pressed

    /** @brief Shows the leading icon (labelImg). */
    property bool showIcon: false
    /** @brief Glyph of the trailing action icon. */
    property string iconName: Styles.icons.flatBtnIcon
    /** @brief Shows the disabled (grey) state and ignores clicks. */
    property bool disabled: false

    /** @c true for a section header row (smaller indent). */
    property bool isSection: false
    /** @brief Left padding of the label; smaller for section rows. */
    readonly property int hPadding: isSection ? Styles.theme.scaleWidth(16) : Styles.theme.scaleWidth(48)

    /** @brief Theme-aware grey used when the button is disabled. */
    readonly property color disabledColor: Styles.color.disabledGray

    // Grey background for disabled rows (visible in both dark and light themes).
    color: disabled ? Styles.color.disabledBg : (isSelected ? Styles.color.darkCerulean : Styles.color.transparent)

    Rectangle {
        color: Styles.color.transparent
        anchors.fill: parent

        AppText {
            id: idImage
            visible: flatRect.showIcon
            text: flatRect.labelImg
            font{family: Styles.font.awesome_6_pro_regular; styleName: "Solid"; pixelSize: idSetting.font.pixelSize}
            color: flatRect.disabled ? Styles.color.disabledText : (flatRect.isSelected ? Styles.color.white : flatRect.actionBtnColor)
            width: 30
            height: (flatRect.height / 2)
            anchors { left: parent.left; leftMargin: flatRect.hPadding; verticalCenter: parent.verticalCenter }
        }

        Column {
            anchors { left: ((flatRect.showIcon) ? idImage.right : parent.left);
                right: idAction.left; verticalCenter: parent.verticalCenter; leftMargin: flatRect.showIcon ? (flatRect.isSection ? Styles.theme.scaleWidth(12) : Styles.theme.scaleWidth(8)) : flatRect.hPadding}
            AppText {
                id: idSetting
                text: flatRect.label
                font.pixelSize: Styles.fontSize.item
                color: flatRect.disabled ? Styles.color.disabledText : (flatRect.isSelected ? Styles.color.white : Styles.theme.darkShade)
                anchors { left: parent.left; leftMargin: flatRect.isSection ? 0 : Styles.item.leftMargin;
                    right: parent.right; rightMargin: Styles.item.leftMargin}
                font.family: Styles.font.family
            }

            AppText {
                id: idSubSetting
                visible: text !== ""
                text: flatRect.subLabel
                font.pixelSize: Styles.fontSize.subItem
                color: flatRect.isSelected ? Styles.color.white : Styles.theme.darkShade
                anchors { left: parent.left; leftMargin: flatRect.isSection ? 0 : Styles.item.leftMargin;
                    right: parent.right; rightMargin: Styles.item.leftMargin}
                Behavior on height {
                    NumberAnimation {
                        duration: 200
                    }
                }
            }
        }

        AppText {
            id: idAction
            height: flatRect.height / 2
            width: height
            anchors{right: parent.right; rightMargin: flatRect.hPadding;
                verticalCenter: parent.verticalCenter}
            color: flatRect.isSelected ? Styles.color.white : Styles.color.checkBoxBlack
            text: flatRect.iconName
            font{family: Styles.font.awesome_6_pro_regular;pixelSize: Styles.fontSize.section} // TODO Need 28
        }
    }

    Rectangle {
        anchors {fill: parent}
        color: Styles.color.transparent
        border.color:  parent.activeFocus ? Styles.theme.lightHighLight : Styles.color.transparent
        border.width: flatRect.isPressed ? 0 : 3
    }

    DottedLine{
        height :1
        width: parent.width-20
        visible :!flatRect.isLast
        anchors{bottom: parent.bottom;horizontalCenter: parent.horizontalCenter }
    }

    MouseArea {
        id: idMouse
        enabled: flatRect.enabled
        anchors.fill: parent
        clip: true
        onClicked: {
            growRect.x = idMouse.mouseX
            growRect.y = flatRect.height / 2
            growRect.opacity = 1
            growAnim.start()
        }
        onPressAndHold: {
            let text = ""
            if(idSetting.truncated) {
                if(flatRect.label !== undefined) {
                    text = flatRect.label
                }
            }
            if(idSubSetting.truncated) {
                if(text !== "") {
                    text += "\n"
                }
                if(flatRect.subLabel !== undefined) {
                    text += flatRect.subLabel
                }
            }
            // mainWindow.toolTip.setToolTip(parent, text, true)
        }
        Rectangle {
            id: growRect
            opacity: 0
            color: "#70000000"
            width: flatRect.width / 100
            height: flatRect.width / 100
            radius: height / 2
            transformOrigin: Item.Center
        }
        SequentialAnimation {
            id: growAnim
            onStopped: {
                flatRect.clicked()
            }

            ParallelAnimation {
                ScaleAnimator { target: growRect; from: 1.0; to: 200.0; duration: 300 }
                OpacityAnimator { target: growRect; from: 1; to: 0; duration: 300 }
            }
        }
    }
}
