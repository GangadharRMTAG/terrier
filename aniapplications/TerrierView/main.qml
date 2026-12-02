import QtQuick
import QtQuick.Controls
import QtQuick.Layouts // Added for professional, non-overlapping GridLayout tools
import org.freedesktop.gstreamer.Qt6GLVideoItem 1.0

ApplicationWindow {
    id: root
    visible: true
    visibility: Window.FullScreen
    width: 800
    height: 800
    color: "#555555" // Medium gray background to expose video edge black bars

    // 1. Listen for the error signal from your C++ PipelineController
    Connections {
        target: pipelineCtrl

        function onCameraError(errorMessage) {
            errorLabel.text = errorMessage
            errorOverlay.visible = true
        }
    }

    // Centered side-by-side layout containing the video frame and control panel
    Row {
        anchors.centerIn: parent
        spacing: 40
        opacity: errorOverlay.visible ? 0.3 : 1.0
        enabled: !errorOverlay.visible

        // 2. Fullscreen Video Content
        // Scaled to fixed 800x800 dimensions in the window center
        GstGLQt6VideoItem {
            id: videoItem
            width: 800
            height: 800

            Component.onCompleted: {
                pipelineCtrl.initializePipeline(videoItem)
            }
        }

        // 3. Control Panel (Fades out and disables if there's an error)
        // Shifted off to the right side of the video layout frame
        Column {
            id: controlsColumn
            spacing: 30
            width: 380 // Set an explicit panel width to secure the child layouts
            anchors.verticalCenter: parent.verticalCenter

            // Crop controls group
            // GridLayout guarantees clean, structured cell separations without overlapping
            GridLayout {
                columns: 2
                rowSpacing: 15
                columnSpacing: 15
                anchors.horizontalCenter: parent.horizontalCenter

                // --- Top Crop ---
                Text {
                    text: "Top:"
                    color: "white"
                    font.pointSize: 14
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Slider {
                    id: topSlider
                    from: 0
                    to: 399
                    stepSize: 1
                    value: pipelineCtrl.topCrop
                    implicitWidth: 300 // Use implicitWidth inside layout structures
                    onMoved: pipelineCtrl.topCrop = value
                }

                // --- Bottom Crop ---
                Text {
                    text: "Bottom:"
                    color: "white"
                    font.pointSize: 14
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Slider {
                    id: bottomSlider
                    from: 0
                    to: 399
                    stepSize: 1
                    value: pipelineCtrl.bottomCrop
                    implicitWidth: 300
                    onMoved: pipelineCtrl.bottomCrop = value
                }

                // --- Left Crop ---
                Text {
                    text: "Left:"
                    color: "white"
                    font.pointSize: 14
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Slider {
                    id: leftSlider
                    from: 0
                    to: 399
                    stepSize: 1
                    value: pipelineCtrl.leftCrop
                    implicitWidth: 300
                    onMoved: pipelineCtrl.leftCrop = value
                }

                // --- Right Crop ---
                Text {
                    text: "Right:"
                    color: "white"
                    font.pointSize: 14
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                }
                Slider {
                    id: rightSlider
                    from: 0
                    to: 399
                    stepSize: 1
                    value: pipelineCtrl.rightCrop
                    implicitWidth: 300
                    onMoved: pipelineCtrl.rightCrop = value
                }
            }

            // Image Flip Checkbox Group
            Column {
                spacing: 15
                anchors.horizontalCenter: parent.horizontalCenter

                CheckBox {
                    id: hFlipCheck
                    text: "Horizontal Flip"
                    checked: pipelineCtrl.hflip
                    onToggled: pipelineCtrl.hflip = checked

                    contentItem: Text {
                        text: hFlipCheck.text
                        font.pointSize: 14
                        color: "white"
                        // leftPadding ensures label text is pushed past the checkbox selection indicator box
                        leftPadding: hFlipCheck.indicator.width + hFlipCheck.spacing
                        verticalAlignment: Text.AlignVCenter
                    }
                }

                CheckBox {
                    id: vFlipCheck
                    text: "Vertical Flip"
                    checked: pipelineCtrl.vflip
                    onToggled: pipelineCtrl.vflip = checked

                    contentItem: Text {
                        text: vFlipCheck.text
                        font.pointSize: 14
                        color: "white"
                        leftPadding: vFlipCheck.indicator.width + vFlipCheck.spacing
                        verticalAlignment: Text.AlignVCenter
                    }
                }

                Button {
                    text: "Simulate Camera Error"
                    onClicked: pipelineCtrl.injectFakeCameraError()
                }
            }
        }
    }

    // 4. Clean Warning / Alert Overlay
    Rectangle {
        id: errorOverlay
        anchors.fill: parent
        color: "#F2111111"
        visible: false

        // This eats touch/mouse inputs to completely lock out the UI
        MouseArea { anchors.fill: parent }

        Column {
            anchors.centerIn: parent
            spacing: 24

            Text {
                text: "⚠️"
                font.pointSize: 54
                anchors.horizontalCenter: parent.horizontalCenter
            }

            Text {
                text: "STREAM STATUS CHANGE"
                color: "#FFCC00" // Warm Amber warning color instead of critical Red
                font.bold: true
                font.pointSize: 26
                anchors.horizontalCenter: parent.horizontalCenter
            }

            Text {
                id: errorLabel
                text: ""
                color: "#E0E0E0"
                font.pointSize: 15
                wrapMode: Text.Wrap
                width: 700
                horizontalAlignment: Text.AlignHCenter
                anchors.horizontalCenter: parent.horizontalCenter
            }

            // Let the user re-link the camera live!
            Button {
                text: "Reconnect Camera"
                anchors.horizontalCenter: parent.horizontalCenter

                onClicked: {
                    // Hide the warning overlay block
                    errorOverlay.visible = false

                    // Trigger the C++ function to completely rebuild and restart the video pipeline
                    pipelineCtrl.restartCamera(videoItem)
                }
            }
        }
    }

    // Clean Keyboard Exit
    Shortcut {
        sequence: "Escape"
        onActivated: pipelineCtrl.stopAndQuit()
    }
}
