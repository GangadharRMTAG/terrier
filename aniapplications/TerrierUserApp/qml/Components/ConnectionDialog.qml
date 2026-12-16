/**
 * @file      qml/Components/ConnectionDialog.qml
 * @brief     Modal "connect to device" popup shown until the middleware handshake succeeds.
 * @details   Shown when the app starts; stays visible until a successful WebSocket
 *            handshake with the middleware. On failure the user can correct the IP
 *            and retry.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import Terrier


Rectangle {
    id: connectionDialog

    /** @brief IP address pre-filled in the address field. */
    property string defaultIp: qsTr("127.0.0.1")

    /** @brief Address being connected to, or empty; avoids restarting the same attempt. */
    property string pendingIp: ""

    // Dimmed backdrop over the whole app
    anchors.fill: parent
    z: 100
    color: "#99000000"
    focus: true

    // Centered card (auto-sizes to its content)
    Rectangle {
        id: card
        anchors.centerIn: parent
        width: Styles.theme.scaleWidth(250)
        height: contentCol.height + Styles.theme.scaleHeight(40)
        radius: Styles.theme.scaleWidth(16)
        color: Styles.theme.cardBackground
        border.color: Styles.color.borderGray
        border.width: 1

        Column {
            id: contentCol
            anchors.centerIn: parent
            width: card.width - Styles.theme.scaleWidth(40)
            spacing: Styles.theme.scaleHeight(10)

            AppText {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Connect to Device")
                color: Styles.color.textDark
                font { bold: true; pixelSize: Styles.fontSize.xl }
            }

            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Styles.theme.scaleWidth(48)
                height: Styles.theme.scaleWidth(48)
                source: "qrc:/icon_Application.png"
                sourceSize.width: 256
                sourceSize.height: 256
                fillMode: Image.PreserveAspectFit
            }

            AppText {
                width: parent.width
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Enter the device IP address and connect.")
                color: Styles.theme.secondaryTextColor
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font { pixelSize: Styles.fontSize.xs }
            }

            TextInputField {
                id: ipField
                anchors.horizontalCenter: parent.horizontalCenter
                textWidth: parent.width
                textHeight: Styles.theme.scaleHeight(34)
                textValue: connectionDialog.defaultIp
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                bgRect.border.color: Styles.color.inputBorder
                bgRect.border.width: 2
                bgRect.radius: 10
                horizontalAlignment: TextInput.AlignHCenter

                onEditingFinished: connectionDialog.tryConnect()
                onTextChanged: connectionDialog.clearFeedback()
            }

            Rectangle {
                id: connectButton
                objectName: "ConnectionDialog.Connect"

                anchors.horizontalCenter: parent.horizontalCenter
                width: Styles.theme.scaleWidth(147)
                height: Styles.theme.scaleHeight(40)

                radius: 14
                color: Styles.color.darkCerulean

                AppText {
                    anchors.centerIn: parent
                    text: qsTr("Connect")
                    font { family: Styles.font.family; bold: true; pixelSize: Styles.fontSize.md }
                    color: Styles.color.textLight
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: connectionDialog.tryConnect()
                }
            }

            AppText {
                id: feedbackText
                width: parent.width
                anchors.horizontalCenter: parent.horizontalCenter
                visible: text !== ""
                text: ""
                color: Styles.color.errorColor
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font { bold: true; pixelSize: Styles.fontSize.xs }
            }
        }
    }

    /** @brief Clears the status / error text. */
    function clearFeedback() {
        if (feedbackText.text !== "")
            feedbackText.text = ""
    }

    /** @brief Validates the entered IP address and starts connecting to the middleware. */
    function tryConnect() {
        let ip = ipField.textValue.trim()
        if (ip === "") {
            feedbackText.text = qsTr("Enter the device IP address")
            return
        }
        // Pressing Connect also ends editing of the address field, which calls this twice.
        if (ip === connectionDialog.pendingIp)
            return
        connectionDialog.pendingIp = ip
        feedbackText.text = qsTr("Connecting...")
        feedbackText.color = Styles.color.warningOrange
        AppInterface.connectToMiddleware(ip)
    }

    Connections {
        target: AppInterface

        function onMiddlewareConnected() {
            connectionDialog.pendingIp = ""
            connectionDialog.visible = false
        }

        function onConnectionErrorOccurred(error) {
            connectionDialog.pendingIp = ""
            feedbackText.color = Styles.color.errorColor
            feedbackText.text = error
        }
    }
}
