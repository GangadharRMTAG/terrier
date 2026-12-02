import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    title: "Bluetooth Secure Authorization Event"
    modal: true
    focus: true
    standardButtons: Dialog.Ok | Dialog.Cancel

    property string devicePath: ""
    property string pinText: ""
    property bool isConfirmation: false
    property bool isNumericPasskeyInput: false
    property bool isLegacyPinInput: false

    anchors.centerIn: parent
    width: Math.min(parent.width * 0.8, 400)

    // Wait until the dialog visual container is fully active on screen
    // then grab input focus away from the underlying main canvas.
    onOpened: {
       if (!isConfirmation) {
           pinInputField.forceActiveFocus()
       }
    }

    ColumnLayout {
        spacing: 15
        width: parent.width

        Label {
            text: root.pinText
            font.pixelSize: 14
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        TextField {
            id: pinInputField
            placeholderText: "Enter matching authorization pin code"
            visible: !root.isConfirmation
            echoMode: TextInput.Password
            inputMethodHints: Qt.ImhDigitsOnly
            Layout.fillWidth: true

            // Allow an external keypad/scanner "Enter" keystroke
            // to cleanly trigger the Dialog's core acceptance loop
            onAccepted: {
                root.accept()
            }
        }
    }

    onAccepted: {
        if (isConfirmation) {
            btManager.submitConfirmation(true)
        } else if (isNumericPasskeyInput) {
            let passkeyNumber = parseInt(pinInputField.text, 10) || 0
            btManager.submitPasskeyInput(passkeyNumber, true)
        } else if (isLegacyPinInput) {
            btManager.submitPinInput(pinInputField.text, true)
        }
        pinInputField.text = ""
    }

    onRejected: {
        if (isConfirmation) {
            btManager.submitConfirmation(false)
        } else if (isNumericPasskeyInput) {
            btManager.submitPasskeyInput(0, false)
        } else if (isLegacyPinInput) {
            btManager.submitPinInput("", false)
        }
        pinInputField.text = ""
    }
}
