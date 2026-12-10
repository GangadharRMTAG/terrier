/**
 * @file      qml/Components/KeyboardLoader.qml
 * @brief     On-screen virtual keyboard panel used on the embedded (i.MX) build.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.VirtualKeyboard
import Terrier

InputPanel {
    id: inputPanel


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
            AppShell.window.scroll(0)
        }
    }

    /** @brief Scrolls the main content so the focused text field is not covered by the keyboard. */
    function calculateKeyboardOverlap()
    {
        let field =AppShell.window.currentTextField

        if(field === null)
        {
            return
        }
        let position =AppShell.mainApp.mapFromItem(field,0,0)
        let fieldBottom =position.y + field.height
        let keyboardTop =AppShell.window.height -inputPanel.height
        if(fieldBottom >= keyboardTop)
        {
            let offset =fieldBottom - keyboardTop
            AppShell.window.scroll(offset)
        }
        else
        {
            AppShell.window.scroll(0)
        }
    }
}
