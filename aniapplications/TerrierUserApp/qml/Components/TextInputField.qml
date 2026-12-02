/**
 * @file      qml/Components/TextInputField.qml
 * @brief     Styled text input field with focus and virtual-keyboard handling.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.Controls
import Terrier



FocusScope {

    id: textInputField
    /** @brief Current text. */
    property alias textValue: textComp.text
    /** @brief Echo mode of the field (e.g. TextInput.Password). */
    property alias isPassword: textComp.echoMode
    /** @brief Validator applied to the input. */
    property alias textValidator: textComp.validator
    /** @brief Makes the field read-only. */
    property alias isReadonly: textComp.readOnly
    /** @brief Width of the text field. */
    property alias textWidth: textComp.width
    /** @brief Height of the text field. */
    property alias textHeight: textComp.height
    /** @brief Validator applied to the input (same as textValidator). */
    property alias validator: textComp.validator // supports basic input validation
    /** @brief Input method hints for the (virtual) keyboard. */
    property int inputMethodHints: 0
    /** @brief Capitalisation of the text. */
    property alias capitalize: textComp.font.capitalization
    /** @brief Maximum number of characters. */
    property alias maximumLength: textComp.maximumLength
    /** @brief Text shown while the field is empty. */
    property alias placeholderText: textComp.placeholderText
    /** @c true when the text satisfies the validator. */
    property alias acceptableInput: textComp.acceptableInput
    /** @brief Font of the text. */
    property alias font: textComp.font
    /** @brief Horizontal text alignment. */
    property alias horizontalAlignment: textComp.horizontalAlignment
    /** @brief Allows selecting text with the mouse. */
    property alias selection: textComp.selectByMouse
    /** @brief Inner margin of the field. */
    property int marginValue: 5
    /** @brief Background rectangle, for styling from outside. */
    property alias bgRect: inputField1

    /**
     * @brief Intended cursor position.
     * @warning Currently aliases textComp.horizontalAlignment, not the cursor position.
     */
    property alias cursorPosition: textComp.horizontalAlignment
    /** @brief The underlying TextField. */
    property alias textField: textComp
    /** @brief Background colour while not focused; empty uses the theme colour. */
    property string fillColor: ""

    /** @brief Emitted when the field gains focus by user interaction. */
    signal clicked()
    /** @brief Emitted when editing is finished (Return or focus loss). */
    signal editingFinished()
    /** @brief Emitted whenever the text changes. */
    signal textChanged()
    /** @brief Emitted when Backspace is pressed. */
    signal backspacePressed()
    /** @brief Emitted when the field receives keyboard focus. */
    signal focusGained()
    /** @brief Emitted when the field loses keyboard focus. */
    signal focusLost()

    height: textHeight + textHeight/12
    width: textWidth

    onFocusChanged: {
        if(focus) {
            textComp.forceActiveFocus()
            focusGained()
        } else
            focusLost()
    }

    TextField {
        id: textComp
        anchors { left: parent.left; right: parent.right }
        inputMethodHints: textInputField.predictiveText()

        echoMode: TextInput.Normal

        font { family: Styles.font.family; bold: true; pixelSize: Styles.fontSize.item; }

        horizontalAlignment: TextInput.AlignLeft
        verticalAlignment: TextInput.AlignVCenter

        color: Styles.color.textDark
        background: inputField1

        onActiveFocusChanged: {
            if(activeFocus) {
                mainWindow.currentTextField = textComp
                textInputField.clicked()
                Qt.inputMethod.show()
                if (textComp.inputMethodHints === Qt.ImhFormattedNumbersOnly ||
                    textComp.inputMethodHints === Qt.ImhDigitsOnly) {
                }
            }
        }

        onEditingFinished: {
            textInputField.editingFinished()
            textComp.focus = false
        }
        onTextChanged: {
            textInputField.textChanged()
        }
        Keys.onPressed: function(event) {
            if(event.key === Qt.Key_Backspace) {
                textInputField.backspacePressed()
            }
        }
        Component.onCompleted: {
            textInputField.textHeight = textInputField.textHeight * 1.3
            cursorPosition = 0
        }
    }


    /**
     * @brief Returns the background colour for the current focus/read-only state.
     * @return Colour value.
     */
    function getTextColor() {
            if (activeFocus) {
                return isReadonly ? Styles.color.textDim : Styles.color.menuOpenBackground
            } else {
                return fillColor === "" ? (isReadonly ? Styles.color.textDim : Styles.color.menuOpenBackground) : fillColor
            }
       }

    /**
     * @brief Returns the border colour for the current focus state.
     * @return Colour value.
     */
    function getBorderColor() {
            if (activeFocus) {
                return "#46A6D1"
            } else {
                return "black"
            }
       }

    /**
     * @brief Returns the input method hints to use.
     * @return inputMethodHints if set, otherwise Qt.ImhNone.
     */
    function predictiveText() {
        if(textInputField.inputMethodHints !== 0) {
            return textInputField.inputMethodHints
        }
        return Qt.ImhNone
    }

    Rectangle {
        id: inputField1
        color: textInputField.getTextColor()
        border.color: textInputField.getBorderColor()
        border.width: 1
    }
}
