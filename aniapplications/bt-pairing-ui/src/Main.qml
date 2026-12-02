import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    visible: true
    width: 640
    height: 480
    title: qsTr("Embedded Linux Bluetooth Console")

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: "Bluetooth Adapter: " + (btManager.adapterPresent ? "Present" : "Not Found")
                font.bold: true
            }
            Item {
                Layout.fillWidth: true
            }
            Label {
                text: "Adapter Power:"
                font.bold: true
            }
            Switch {
                checked: btManager.adapterPowered
                enabled: btManager.adapterPresent
                onClicked: btManager.setAdapterPowered(checked)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Button {
                text: "Start Classic Scan"
                enabled: btManager.adapterPowered && !btManager.isScanning
                onClicked: btManager.startScan()
            }
            Button {
                text: "Stop Scan"
                enabled: btManager.isScanning
                onClicked: btManager.stopScan()
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: btManager.devices

            delegate: ItemDelegate {
                width: parent.width
                // Expand the height symmetrically
                topPadding: 16
                bottomPadding: 16

                contentItem: RowLayout {
                    spacing: 15
                    ColumnLayout {
                        Layout.fillWidth: false
                        spacing: 2 // Keeps elements tight and readable

                        // 1. Main Display Name
                        Label {
                            text: modelData.name ? modelData.name : "Unknown Device"
                            font.bold: true
                            font.pixelSize: 14
                        }

                        // Visual Category Tag Indicator Block
                        Rectangle {
                            color: modelData.deviceCategory === "Printer" ? "#3498db" : // Blue Tag
                                   modelData.deviceCategory === "Barcode Scanner" ? "#9b59b6" : // Purple Tag
                                   modelData.deviceCategory === "GPS Receiver" ? "#e67e22" : // Orange Tag
                                   palette.midlight
                            radius: 4
                            implicitWidth: categoryLabel.implicitWidth + 10
                            implicitHeight: categoryLabel.implicitHeight + 4

                            Label {
                                id: categoryLabel
                                anchors.centerIn: parent
                                text: modelData.deviceCategory
                                color: "white"
                                font.pixelSize: 10
                                font.bold: true
                            }
                        }

                        // 2. Hardware MAC Address (Always Visible)
                        Label {
                            text: modelData.address //+ (modelData.isBound ? " -> /dev/" + modelData.allocatedNode : "")
                            color: palette.placeholderText
                            font.family: "Monospace"
                            font.pixelSize: 12
                        }

                        // 3. Live RSSI Signal Strength Display
                        Label {
                            text: "Signal Strength: " + (modelData.rssi ? modelData.rssi + " dBm" : "N/A")
                            font.pixelSize: 12
                            font.bold: true
                            // Color transition logic based on classic signal ranges
                            color: modelData.rssi === 0 ? palette.placeholderText :
                                   modelData.rssi >= -60 ? "#2ecc71" :  // Excellent (Green)
                                   modelData.rssi >= -80 ? "#f39c12" :  // Fair (Orange)
                                                           "#e74c3c"    // Weak (Red)
                            visible: btManager.isScanning && modelData.rssi !== 0
                        }

                        // 4. Dynamic Virtual Port Binding (Visible ONLY when bound)
                        Label {
                            text: "Port: /dev/" + modelData.allocatedNode
                            color: palette.placeholderText
                            font.italic: true
                            font.pixelSize: 12
                            visible: modelData.isBound // Hides the layout element completely if empty
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    RowLayout {
                        // 1. The Pair Button
                        Button {
                            text: modelData.pairingInProgress ? "Pairing..." : (modelData.paired ? "Paired" : "Pair")
                            enabled: !modelData.paired && !modelData.pairingInProgress && !modelData.unpairingInProgress
                            onClicked: {
                                btManager.pairDevice(modelData.path)
                            }
                        }

                        // 2. The Separate Unpair Button
                        Button {
                            text: modelData.unpairingInProgress ? "Unpairing..." : "Unpair"
                            enabled: modelData.paired && !modelData.pairingInProgress && !modelData.unpairingInProgress
                            onClicked: {
                                btManager.unpairDevice(modelData.path)
                            }
                        }

                        CheckBox {
                            text: "Trust"
                            checked: modelData.trusted
                            enabled: modelData.paired && !modelData.unpairingInProgress
                            onClicked: btManager.trustDevice(modelData.path, checked)
                        }

                        // --- REPLACED SPP CONNECT WITH DYNAMIC BIND/UNBIND TTY ---
                        Button {
                            text: modelData.isBound ? "Unbind TTY" : "Bind TTY"
                            enabled: /*modelData.paired && */!modelData.unpairingInProgress // allow unpaired printers to bind
                            onClicked: {
                                if (modelData.isBound) {
                                    btManager.disconnectSPP(modelData.address)
                                } else {
                                    btManager.connectSPP(modelData.path, modelData.address)
                                }
                            }
                        }
                    }
                }
                // BACKGROUND SEPARATOR LINE: Anchor a thin rectangle to the bottom edge of the row
                background: Rectangle {
                    color: "transparent" // Keep the main row background clean

                    Rectangle {
                        anchors.bottom: parent.bottom
                        anchors.left: parent.left
                        anchors.right: parent.right
                        height: 1 // 1 pixel thick divider line
                        color: palette.midlight // System theme compliant subtle divider color
                    }
                }
            }
        }
    }

    PinDialog {
        id: pinDialog
    }

    Connections {
        target: btManager
        function onShowPinPrompt(devicePath, pinCode) {
            pinDialog.devicePath = devicePath

            // Reset tracking properties
            pinDialog.isConfirmation = false
            pinDialog.isNumericPasskeyInput = false
            pinDialog.isLegacyPinInput = false

            if (pinCode === "REQUIRES_NUMERIC_PASSKEY_INPUT") {
                // New SSP Asynchronous Passkey Input Mode
                pinDialog.pinText = "Enter 6-digit Passkey below"
                pinDialog.isNumericPasskeyInput = true

            } else if (pinCode === "") {
                // Legacy PIN text entry requested
                pinDialog.pinText = "Enter PIN Code below"
                pinDialog.isLegacyPinInput = true

            } else {
                // Numeric Comparison / Display Mode (the string contains an actual number)
                pinDialog.pinText = "Confirm PIN: " + pinCode
                pinDialog.isConfirmation = true
            }

            pinDialog.open()
        }
    }
}
