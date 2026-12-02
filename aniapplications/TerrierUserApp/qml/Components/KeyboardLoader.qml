/**
 * @file      qml/Components/KeyboardLoader.qml
 * @brief     On-screen virtual keyboard panel used on the embedded (i.MX) build.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.VirtualKeyboard
import QtQuick.VirtualKeyboard.Settings

InputPanel {
    id: inputPanel

    /** @brief Default keyboard locale. */
    property string lang: "en_GB"

    width: parent ? parent.width : 480

    y: Qt.inputMethod.visible
       ? parent.height - height
       : parent.height

    z: 1000

    visible: Qt.inputMethod.visible

    onVisibleChanged:
    {
        if(visible)
        {
            Qt.callLater(calculateKeyboardOverlap)
        }
        else
        {
            mainWindow.scroll(0)
        }
    }

    /**
     * @brief Sets the virtual keyboard locale.
     * @param newLang Locale name; an empty string restores lang.
     */
    function setVirtualKbLang(newLang)
    {
        VirtualKeyboardSettings.locale =
                newLang === "" ? lang : newLang
    }

    /** @brief Scrolls the main content so the focused text field is not covered by the keyboard. */
    function calculateKeyboardOverlap()
    {
        let field =mainWindow.currentTextField

        if(field === null)
        {
            console.log("No active TextField")
            return
        }
        let position =mainWindow.mainApp.mapFromItem(field,0,0)
        let fieldBottom =position.y + field.height
        let keyboardTop =mainWindow.height -inputPanel.height
        if(fieldBottom >= keyboardTop)
        {
            let offset =fieldBottom - keyboardTop
            mainWindow.scroll(offset)
        }
        else
        {
            mainWindow.scroll(0)
        }
    }
}
