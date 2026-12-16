/**
 * @file      qml/Pages/MultipleTests.qml
 * @brief     Settings page for repeat tests, averaging, and batch mode.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Terrier

SettingsPage {
    id: multipleTestPage
    objectName: "MultipleTestsPage"
    title: qsTr("Multiple Tests")

    pageData: AppInterface.settings.multipleTestSettings
    /** @brief Received multiple test settings; empty until they arrive. */
    readonly property var originalTests: (_pageDataOriginal && _pageDataOriginal.multipleTests) || {}
    /** @brief Received repeat test settings. */
    readonly property var originalRepeatTests: originalTests.repeatTests || {}
    /** @brief Received averaging settings. */
    readonly property var originalAveraging: originalTests.averaging || {}
    /** @brief Received batch settings. */
    readonly property var originalBatch: originalTests.batch || {}
    /** @brief Index of the selected multiple test type in sectionsList. */
    property int selectedTestIndex: -1
    /** @brief Last valid repeat count, restored when invalid input is entered. */
    property string previousValidRepeatCount: String(multipleTestPage.originalRepeatTests.count ?? "")
    /** @brief Selected multiple test type ("repeatTests", "averaging", "batch" or "none"). */
    readonly property string selectedType: selectedTestIndex >= 0 ? sectionsList.get(selectedTestIndex).type : "none"



    currentPageData: ({
        "multipleTests": {
            "averaging": {
                "autoStopCount": manualButton.checked
                                 ? 0
                                 : stopButton.checked
                                 ? Number(autoCount.text)
                                 : Number(alertCount.text),

                "mode": manualButton.checked
                        ? "manualStop"
                        : stopButton.checked
                        ? "autoStop"
                        : "autoAlert"
            },

            "batch": {
                "selectedTemplate": batchTemplateField.text
            },

            "repeatTests": {
                "count": Number(repeatCount.text),
                "enableAverage": chkEnableAverage.checked,
                "promptMessage": chkPrompt.checked
            },

            "type": selectedType
        }
    })


    ListModel {
        id: sectionsList
        ListElement { name: qsTr("Repeat tests"); type: "repeatTests" }
        ListElement { name: qsTr("Average"); type: "averaging" }
        ListElement { name: qsTr("Batch tests"); type: "batchTests" }
        ListElement { name: qsTr("None"); type: "none" }
    }


    /**
     * @brief Returns @p val, or @p defVal when it is undefined.
     * @param val Value to check.
     * @param defVal Fallback value.
     * @return @p val or @p defVal.
     */
    function verify(val, defVal) {
        return val ? val : defVal
    }

    /** @brief Stores the edited multiple test settings and sends them to the middleware. */
    function doSave() {
        let cfg = currentPageData
        if (!cfg){
            return
        }
        AppInterface.settings.multipleTestSettings = cfg
        AppInterface.analysis.setMultipleTestSettings(cfg)
    }

    /** @brief Numeric text field used for the repeat / averaging counts. */
    component Field: TextField {
        width: Styles.theme.scaleWidth(100)
        height: Styles.theme.scaleHeight(44)
        horizontalAlignment: Text.AlignHCenter
        inputMethodHints: Qt.ImhDigitsOnly
        font.pixelSize: Styles.fontSize.item
        color: Styles.color.textDark
        background: Rectangle {
            color: Styles.color.textLight
            border.color: parent.activeFocus ? Styles.color.highlight
                                             : Styles.color.tableRowSeparator
            border.width: 1
            radius: 2
        }
    }

    /** @brief Thin horizontal separator line. */
    component Line: Rectangle {
        width: parent ? parent.width : 1
        height: 1
        color: Styles.color.gainsboro
    }

    Column {
        anchors.fill: parent

        Header {
            id: header
            width: parent.width
            title: qsTr("Multiple Tests")
            titleIcon: Styles.icons.target
            backgroundColor: Styles.color.white
            textColor: Styles.color.pureBlack
            onBackClicked: {
                multipleTestPage.saveChanges()
                AppShell.pageManager.popAction()
            }
            onCloseClicked: {
                multipleTestPage.saveChanges()
                AppShell.pageManager.popAction()
            }
        }

        Flickable {
            width: parent.width
            height: parent.height - Styles.theme.scaleHeight(44)
            contentHeight: body.height + Styles.theme.scaleHeight(20)
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: body
                width: parent.width
                topPadding: Styles.theme.scaleHeight(20)
                spacing: Styles.theme.scaleHeight(15)

                AppText {
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Select a Test")
                    height: Styles.theme.scaleHeight(32)
                }

                ComboBox {
                    id: typeCombo
                    anchors {
                        left: parent.left
                        right: parent.right
                        leftMargin: Styles.theme.scaleWidth(20)
                        rightMargin: Styles.theme.scaleWidth(20)
                    }
                    model: sectionsList
                    textRole: "name"
                    currentIndex: multipleTestPage.selectedTestIndex
                    height: Styles.theme.scaleHeight(44)
                    onActivated: function(index) {

                           if (sectionsList.get(index).type === "repeatTests") {

                               let beamConfig = AppInterface.settings.beamConfiguration || {}
                               let beams = beamConfig.beams || []

                               for (let i = 0; i < beams.length; ++i) {

                                   if (Number(beams[i].max) < 3) {
                                       shortBeamPopup.open()
                                       typeCombo.currentIndex = selectedTestIndex
                                       return
                                   }
                               }
                           }

                           selectedTestIndex = index
                       }

                    background: Rectangle { color: Styles.color.dropDownClose; radius: 4 }
                    contentItem: AppText {
                        leftPadding: 12
                        text: typeCombo.displayText
                        verticalAlignment: Text.AlignVCenter
                        color: Styles.color.textDark
                    }
                }

                Line {
                    visible: repeatSection.visible || averageSection.visible
                    anchors {
                        left: parent.left
                        right: parent.right
                        leftMargin: Styles.theme.scaleWidth(20)
                        rightMargin: Styles.theme.scaleWidth(20)
                    }
                }

                Column {
                    id: repeatSection
                    width: parent.width
                    spacing: Styles.theme.scaleHeight(15)
                    visible: multipleTestPage.selectedType === "repeatTests"
                    leftPadding: Styles.theme.scaleWidth(20)
                    rightPadding: Styles.theme.scaleWidth(20)

                    Row {
                        spacing: Styles.theme.scaleHeight(15)
                        AppText {
                            anchors.verticalCenter: repeatCount.verticalCenter
                            text: qsTr("Number of tests:")
                        }
                        Field {
                            id: repeatCount
                            text: String(multipleTestPage.originalRepeatTests.count ?? "")
                            validator: IntValidator { bottom: 2; top: 99999 }
                            color: acceptableInput ? Styles.color.pureBlack : Styles.color.errorColor
                        }

                    }

                    CustomCheckBox {
                        id: chkPrompt
                        width: parent.width - Styles.theme.scaleWidth(40)
                        checked: verify(multipleTestPage.originalRepeatTests.promptMessage,false)
                        text: qsTr("Prompt after each test")
                    }

                    CustomCheckBox {
                        id: chkEnableAverage
                        width: parent.width - Styles.theme.scaleWidth(40)
                        checked: (Number(repeatCount.text) >= 2) ? verify(multipleTestPage.originalRepeatTests.enableAverage,false) : false
                        text: qsTr("Enable average")
                        enabled: Number(repeatCount.text) >= 2
                    }

                    AppText {
                        width: parent.width - Styles.theme.scaleWidth(40)
                        color: Styles.color.errorColor
                        text: qsTr("Number of tests must be greater than one.")
                        visible: Number(repeatCount.text) < 2
                    }
                }

                Column {
                    id: averageSection
                    width: parent.width
                    spacing: Styles.theme.scaleHeight(15)
                    visible: multipleTestPage.selectedType === "averaging"
                    leftPadding: Styles.theme.scaleWidth(20)
                    rightPadding: Styles.theme.scaleWidth(20)

                    ButtonGroup { id: avggroup }

                    CustomRadioButton {
                        id: manualButton
                        width: parent.width - Styles.theme.scaleWidth(40)
                        ButtonGroup.group: avggroup
                        text: qsTr("Manual Stop")
                        checked: verify(multipleTestPage.originalAveraging.mode === "manualStop", false)
                    }

                    Row {
                        spacing: Styles.theme.scaleHeight(30)
                        CustomRadioButton {
                            id: stopButton
                            anchors.verticalCenter: parent.verticalCenter
                            ButtonGroup.group: avggroup
                            text: qsTr("Auto Stop")
                            checked: verify(multipleTestPage.originalAveraging.mode === "autoStop",false)
                        }
                        Field {
                            id: autoCount
                            anchors.verticalCenter: parent.verticalCenter
                            enabled: stopButton.checked
                            text: String(multipleTestPage.originalAveraging.autoStopCount ?? "")
                            validator: IntValidator { bottom: 2; top: 99999 }
                            onTextChanged: {
                                if (alertCount.text !== text){
                                    alertCount.text = text
                                }
                            }
                        }

                    }

                    Row {
                        spacing: Styles.theme.scaleHeight(30)
                        CustomRadioButton {
                            id: alertButton
                            anchors.verticalCenter: parent.verticalCenter
                            ButtonGroup.group: avggroup
                            text: qsTr("Auto Alert")
                            checked: verify( multipleTestPage.originalAveraging.mode === "autoAlert",false)
                        }

                        Field {
                            id: alertCount
                            anchors.verticalCenter: parent.verticalCenter
                            enabled: alertButton.checked
                            text: String(multipleTestPage.originalAveraging.autoStopCount ?? "")
                            validator: IntValidator { bottom: 2; top: 99999 }
                            onTextChanged: {
                                if (autoCount.text !== text){
                                    autoCount.text = text
                                }
                            }
                        }
                    }
                }

                Column {
                    width: parent.width
                    spacing: Styles.theme.scaleHeight(15)
                    visible: multipleTestPage.selectedType === "batchTests"
                    leftPadding: Styles.theme.scaleWidth(20)
                    rightPadding: Styles.theme.scaleWidth(20)

                    AppText {
                        text: qsTr("Batch test template:")
                        height: Styles.theme.scaleHeight(32)
                    }

                    TextField {
                        id: batchTemplateField
                        width: parent.width - Styles.theme.scaleWidth(40)
                        height: Styles.theme.scaleHeight(44)
                        readOnly: true
                        font.pixelSize: Styles.fontSize.item
                        color: Styles.color.pureBlack
                        text: multipleTestPage.originalBatch.selectedTemplate || ""
                        background: Rectangle {
                            color: Styles.color.textLight
                            border.color: parent.activeFocus
                                         ? Styles.color.highlight
                                         : Styles.color.tableRowSeparator
                            border.width: 1
                            radius: 2
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                batchTemplatePopup.open()
                            }
                        }
                    }

                    AppText {
                        text: qsTr("Please select a batch template")
                        color: Styles.color.errorColor
                        visible: batchTemplateField.text === ""
                    }
                }
            }
        }
    }


    Popup {
        id: batchTemplatePopup
        anchors.centerIn: Overlay.overlay
        width: Styles.theme.scaleWidth(264)
        height: Styles.theme.scaleHeight(259)
        background: Rectangle {
           color: Styles.color.textLight
           border.color: Styles.color.tableRowSeparator
           border.width: 1
           radius: 4
         }
        Item {
            anchors.fill: parent
            anchors.margins: Styles.theme.scaleWidth(20)
            Rectangle {
                id: templateheader
                width: parent.width
                height: Styles.theme.scaleHeight(44)
                color: Styles.color.darkCerulean

                AppText {
                    anchors.centerIn: parent
                    text: qsTr("Choose Template")
                    color: Styles.color.textLight
                    font.pixelSize: Styles.fixedFontSize.passFailHeader
                }
            }


            ListView {
                id: templateList
                anchors.top: templateheader.bottom
                anchors.topMargin: 10

                anchors.left: parent.left
                anchors.right: parent.right

                height: Styles.theme.scaleHeight(99)

                model: AppInterface.settings.batchModeTemplateList.templates

                delegate: Rectangle {
                    id: templateRow
                    required property var modelData

                    width: templateList.width
                    height: Styles.theme.scaleHeight(44)
                    RadioButton {
                        id: control
                        anchors.left: parent.left
                        anchors.leftMargin: Styles.theme.scaleWidth(10)
                        text: templateRow.modelData
                        font.pixelSize: Styles.fontSize.section
                        checked: batchTemplateField.text === templateRow.modelData
                        indicator: Rectangle {
                            implicitWidth: Styles.theme.scaleWidth(24)
                            implicitHeight: Styles.theme.scaleHeight(24)
                            x: 0
                            y: parent.height / 2 - height / 2
                            radius: width / 2
                            border.width: 2
                            border.color: control.checked ? Styles.color.darkCerulean : Styles.color.radioDim

                            Rectangle {
                                anchors.centerIn: parent
                                width: 12
                                height: 12
                                radius: width / 2
                                color: Styles.color.darkCerulean
                                visible: control.checked
                                }
                            }

                            onClicked: {
                                batchTemplateField.text = templateRow.modelData
                                batchTemplatePopup.close()
                               }
                          }
                     }
              }


            Button {
                id: cancelButton
                width: Styles.theme.scaleWidth(170)
                height: Styles.theme.scaleHeight(44)
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 10
                anchors.horizontalCenter: parent.horizontalCenter
                AppText {
                    text: qsTr("Cancel")
                    color: Styles.color.textLight
                    font.pixelSize: Styles.fontSize.pageSection
                    anchors.centerIn: parent
                }
                background: Rectangle{
                  anchors.fill: parent
                  color: Styles.color.darkCerulean
                  radius: 3
                }
                onClicked: {
                    batchTemplatePopup.close()
                }
            }
        }
    }

    Popup {
        id: shortBeamPopup
        anchors.centerIn: Overlay.overlay
        width: Math.min(parent.width - 40, 360)
        height: 200
        modal: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        background: Rectangle {
            color: Styles.color.textLight
            radius: 4
            border.color: Styles.color.tableRowSeparator
        }
        Column {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 12
            AppText {
                width: parent.width
                text: qsTr("Action Not Allowed")
                font.bold: true
                font.pixelSize: Styles.fontSize.header
            }
            AppText {
                width: parent.width
                wrapMode: Text.WordWrap
                text: qsTr("Cannot enable repeat tests if any beam's test time is less than 3 seconds.")
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("OK")
                onClicked: shortBeamPopup.close()
            }
        }
    }

    /**
     * @brief Returns the index of a multiple test type in sectionsList.
     * @param type Type name.
     * @return Index of the type, or 3 ("none") if not found.
     */
    function getMultiTestTypeIndex(type) {
        for (let i = 0; i < sectionsList.count; ++i) {
            if (sectionsList.get(i).type === type){
                return i
            }
        }
        return 3
    }


    onDataLoaded: {
        selectedTestIndex = getMultiTestTypeIndex(originalTests.type)
        typeCombo.currentIndex = selectedTestIndex
    }

    Component.onCompleted: {
        AppInterface.analysis.refreshMultipleTestSettings()
        AppInterface.analysis.getBatchModeTemplateList()
    }
}
