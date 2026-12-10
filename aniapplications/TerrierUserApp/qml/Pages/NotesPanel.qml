/**
 * @file      qml/Pages/NotesPanel.qml
 * @brief     Overlay panel showing test metadata and notes.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Terrier

Rectangle {
    id: root

    anchors.fill: parent
    color: Styles.theme.cardBackground

    /** @brief Test notes to display: array of {label, value}. */
    property var notesData: []

    /** @brief Emitted when the panel is closed. */
    signal closeNotes()


    Column {
        anchors.fill: parent
        spacing: Styles.theme.scaleHeight(10)
        padding: Styles.theme.scaleWidth(20)

        // ===== HEADER =====
        Rectangle {
            width: parent.width
            height: Styles.theme.scaleHeight(44)
            color: Styles.color.darkCerulean

            AppText {
                anchors.centerIn: parent
                text: "Test Notes"
                color: Styles.color.textLight
                font.pixelSize: Styles.fixedFontSize.passFailHeader
                font.bold: true
            }
        }

        // ===== NOTES LIST =====
        ListView {
            id: notesList

            width: parent.width
            height: parent.height - 200

            model: root.notesData

            delegate: Rectangle {
                id: noteRow
                required property var modelData

                width: parent ? parent.width : 0
                height: Styles.theme.scaleHeight(44)
                color: Styles.color.transparent

                Row {
                    anchors.fill: parent
                    spacing: Styles.theme.scaleHeight(10)

                    // LABEL
                    Rectangle {
                        width: parent.width * 0.35
                        height: parent.height
                        color: Styles.color.transparent

                        AppText {
                            anchors.centerIn: parent
                            text: noteRow.modelData.label
                            font.pixelSize: Styles.fontSize.pageSection
                            color: Styles.color.pureBlackColor
                        }
                    }

                    // VALUE
                    Rectangle {
                        width: parent.width * 0.5
                        height: parent.height
                        color: Styles.color.transparent

                        TextInputField {
                            anchors.centerIn: parent
                            width: parent.width
                            height: Styles.theme.scaleHeight(44)
                            textValue: noteRow.modelData.info
                        }
                    }
                }
            }
        }

        // ===== CLOSE BUTTON =====
        Button {

            width: parent.width * 0.5
            height: Styles.theme.scaleHeight(44)
            anchors.horizontalCenter: parent.horizontalCenter

            background: Rectangle {
                color: Styles.color.darkCerulean
            }

            AppText {
                anchors.centerIn: parent
                text: "Ok"
                color: Styles.color.textLight
                font.pixelSize: Styles.fontSize.pageSection
            }

            onClicked: {
                root.closeNotes()
            }
        }
    }
}
