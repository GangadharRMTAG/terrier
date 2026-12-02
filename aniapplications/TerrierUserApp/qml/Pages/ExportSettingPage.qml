/**
 * @file      qml/Pages/ExportSettingPage.qml
 * @brief     Settings page for export file type, template, and destination.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Terrier

SettingsPage {
    id: exportPage

    /** @brief Selected export (CSV) template. */
    property string selectedTemplate: ""
    /** @brief Selected PDF report template. */
    property string selectedPdfTemplate: ""
    /** @brief Selected export file type (e.g. "PDF" or "CSV"). */
    property string selectedFileType: ""
    /** @brief Template type whose list is shown in the template popup ("PDF" or export). */
    property string requestedTemplateType: ""
    /** @brief Selected export destination. */
    property string selectedDestination: ""
    /** @brief Available export destinations. */
    property var destinationList: []
    /** @brief Opens the template popup once the requested template list has arrived. */
    property bool templatePopupRequested: false

    /** @brief Includes the aiming camera image in the export. */
    property bool aimingImage: false
    /** @brief Includes the sample camera image in the export. */
    property bool sampleImage: false
    /** @brief Exports automatically after each test. */
    property bool autoExport: false
    /** @brief Uses a custom export file name. */
    property bool fileCustom: false
    /** @brief Uses the default export file name. */
    property bool fileDefault: false
    /** @brief Custom export file name. */
    property string customFileName: ""


    title: qsTr("Export Settings")
    objectName: "ExportPage"
    pageData : AppInterface.settings.exportSettings

    /**
     * @brief Returns @p value, or @p defaultValue when it is undefined.
     * @param value Value to check.
     * @param defaultValue Fallback value.
     * @return @p value or @p defaultValue.
     */
    function verify(value, defaultValue) {
        return value !== undefined ? value : defaultValue
    }

    /** @brief Stores the edited export settings and sends them to the middleware. */
    function doSave() {
        let cfg = currentPageData
        if(!cfg){
            return
        }
        AppInterface.settings.exportSettings = cfg
        AppInterface.analysis.setExportSettings(cfg)
        console.log("EXPORT SETTINGS:",JSON.stringify(cfg))
    }

    Connections {
        target: AppInterface.settings
        function onExportTemplateListChanged(){
            console.log("EXPORT TEMPLATE LIST:",AppInterface.settings.exportTemplateList)
            if(exportPage.templatePopupRequested)
            {
                Qt.callLater(function(){
                    pdfTemplatePopup.open()
                })

                exportPage.templatePopupRequested = false
            }
        }
        function onPdfTemplateListChanged(){
            console.log("PDF TEMPLATE LIST:",AppInterface.settings.pdfTemplateList)
            if(exportPage.templatePopupRequested)
            {
                Qt.callLater(function(){
                    pdfTemplatePopup.open()
                })
                exportPage.templatePopupRequested = false
            }
        }
    }
    currentPageData: ({
                          "fileType": selectedFileType,
                          "selectedPdfLayout": selectedPdfTemplate,
                          "selectedTemplate": selectedTemplate,
                          "selectedLocation": selectedDestination,
                          "locationList": {
                              "location1": destinationList[0],
                              "location2": destinationList[1],
                              "location3": destinationList[2]
                          },
                          "autoExport": chkAutoExport.checked,
                          "templateOverride": {
                              "inlineImage": chkAimingImage.checked,
                              "spectrum": chkSampleImage.checked
                          },
                          "fileName": {
                              "custom": optCustom.checked,
                              "default": optDefault.checked,
                              "customFileName": txtCustomFileName.text
                          }
                      })

    // FILE TYPE POPUP
    Popup {
        id: fileTypePopup
        width: parent.width - 40
        height: Styles.theme.scaleHeight(250)
        anchors.centerIn: parent
        modal: true
        focus: true
        background: Rectangle {
            color: Styles.color.white
            radius: 8
            border.color: Styles.color.borderGray
        }
        Column {
            anchors.fill: parent
            spacing: 0
            AppText {
                width: parent.width
                height: Styles.theme.scaleHeight(44)
                text: qsTr("Choose File Type")
                font.pixelSize: Styles.theme.scaleHeight(18)
                color: Styles.color.dimGray
                verticalAlignment: Text.AlignVCenter
                leftPadding: 15
            }
            CustomRadioButton {
                width: parent.width
                height: Styles.theme.scaleHeight(45)
                text: qsTr("CSV")
                checked: exportPage.selectedFileType === "CSV"
                onClicked: {
                    exportPage.selectedFileType = "CSV"
                    console.log("Selected File Type:",exportPage.selectedFileType)
                    fileTypePopup.close()
                }
            }
            CustomRadioButton {
                width: parent.width
                height: Styles.theme.scaleHeight(45)
                text: qsTr("PDF")
                checked: exportPage.selectedFileType === "PDF"
                onClicked: {
                    exportPage.selectedFileType = "PDF"
                    console.log("Selected File Type:",exportPage.selectedFileType)
                    exportPage.doSave()
                    fileTypePopup.close()
                }
            }
            CustomRadioButton {
                width: parent.width
                height: Styles.theme.scaleHeight(45)
                text: qsTr("JSON")
                checked: exportPage.selectedFileType === "JSON"
                onClicked: {
                    exportPage.selectedFileType = "JSON"
                    console.log("Selected File Type:",exportPage.selectedFileType)
                    fileTypePopup.close()
                }
            }
            Item {
                width: parent.width
                height: Styles.theme.scaleHeight(5)
            }
            Button {
                width: parent.width - 40
                height: Styles.theme.scaleHeight(35)
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Cancel")
                background: Rectangle {
                    radius: 20
                    color: Styles.color.ceruleanBlue
                }
                contentItem: AppText {
                    text: qsTr("Cancel")
                    color: Styles.color.white
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    fileTypePopup.close()
                }
            }
        }
    }

    //Template Popup
    Popup {
        id: pdfTemplatePopup
        width: Styles.theme.scaleWidth(270)
        height: Styles.theme.scaleHeight(340)
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        padding: 0
        background: Rectangle {
            color:Styles.color.white
            radius: 8
            border.color: Styles.color.borderGray
            border.width: 1
        }
        Column {
            anchors.fill: parent
            spacing: 0
            AppText {
                width: parent.width
                height: Styles.theme.scaleHeight(55)
                text: qsTr("Choose Template")
                font.pixelSize: Styles.theme.scaleHeight(20)
                color: Styles.color.dimGray
                verticalAlignment: Text.AlignVCenter
                leftPadding: 15
            }
            ListView {
                id: pdfTemplateListView
                width: parent.width
                height: Styles.theme.scaleHeight(225)
                model: exportPage.requestedTemplateType === "PDF" ? AppInterface.settings.pdfTemplateList: AppInterface.settings.exportTemplateList
                clip: true
                delegate: Item {
                    id: templateDelegate
                    required property var modelData

                    width: pdfTemplateListView.width
                    height: Styles.theme.scaleHeight(45)
                    CustomRadioButton {
                        anchors.fill: parent
                        text: templateDelegate.modelData
                        checked:exportPage.requestedTemplateType === "PDF"?exportPage.selectedPdfTemplate === templateDelegate.modelData:exportPage.selectedTemplate === templateDelegate.modelData
                        onClicked: {
                            if(exportPage.requestedTemplateType === "PDF") {
                                exportPage.selectedPdfTemplate = templateDelegate.modelData
                            }
                            else {
                                exportPage.selectedTemplate = templateDelegate.modelData
                            }
                            console.log("Selected Template:",templateDelegate.modelData)
                            exportPage.doSave()
                            pdfTemplatePopup.close()
                        }
                    }
                }
            }
            Item {
                width: parent.width;height: Styles.theme.scaleHeight(10)
            }
            Button {
                width: parent.width - 70
                height: Styles.theme.scaleHeight(40)
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Cancel")
                background: Rectangle {
                    radius: 20
                    color: Styles.color.ceruleanBlue
                }
                contentItem: AppText {
                    text: qsTr("Cancel")
                    color: Styles.color.white
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.pixelSize: Styles.theme.scaleHeight(14)
                }
                onClicked: {
                    pdfTemplatePopup.close()
                }
            }
        }
    }

    //destination
    Popup {
        id: destinationPopup
        width: Styles.theme.scaleWidth(270)
        height: Styles.theme.scaleHeight(270)
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        background: Rectangle {
            color: Styles.color.white
            radius: 8
            border.color: Styles.color.borderGray
        }
        Column {

            anchors.fill: parent
            AppText {
                width: parent.width
                height: Styles.theme.scaleHeight(50)
                text: qsTr("Choose Destination")
                font.pixelSize: Styles.theme.scaleHeight(20)
                color: Styles.color.dimGray
                leftPadding:15
                verticalAlignment: Text.AlignVCenter
            }
            ListView {
                width: parent.width
                height: Styles.theme.scaleHeight(150)
                model: exportPage.destinationList.filter(function(x){
                    return x !== undefined && x !== ""
                })
                delegate: CustomRadioButton {
                    id: destinationOption
                    required property var modelData

                    width: parent.width
                    height:Styles.theme.scaleHeight(45)
                    text: modelData
                    checked:exportPage.selectedDestination === modelData
                    onClicked: {
                        exportPage.selectedDestination =modelData
                        console.log("Selected Destination:",modelData)
                        exportPage.doSave()
                        destinationPopup.close()
                    }
                }
            }

            Item {
                width: parent.width
                height: Styles.theme.scaleHeight(10)
            }

            Button {
                width: parent.width - 70
                height: Styles.theme.scaleHeight(40)
                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("Cancel")

                background: Rectangle {
                    radius: 20
                    color: Styles.color.ceruleanBlue
                }

                contentItem: AppText {
                    text: qsTr("Cancel")
                    color: Styles.color.white
                    font.pixelSize: Styles.fontSize.item
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                onClicked: {
                    destinationPopup.close()
                }
            }
        }
    }

    //main content//
    Column {
        id: mainColumn
        width: parent.width
        height: parent.height
        spacing: 0

        Header {
            id: exportHeader
            width: parent.width
            title: qsTr("Export Settings")
            titleIcon: Styles.icons.target
            backgroundColor: Styles.color.white
            textColor: Styles.color.pureBlack
            onBackClicked: {
                exportPage.saveChanges()
                mainApp.pageManager.popAction()
            }
            onCloseClicked: {
                exportPage.saveChanges()
                mainApp.pageManager.popAction()
            }
        }

        Flickable {
            id: exportFlickable
            width: mainColumn.width
            height: mainColumn.height - exportHeader.height
            anchors.left: parent.left
            clip: true
            contentWidth: width
            contentHeight: exportContent.height
            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
            }
            Column {
                id: exportContent
                width: parent.width

                spacing: 0
                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(30)
                    color: Styles.color.sectionBackground


                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.theme.scaleWidth(10)
                            verticalCenter: parent.verticalCenter
                        }
                        text: qsTr("File Type")
                        color: Styles.color.dimGray
                        font.pixelSize: Styles.theme.scaleHeight(14)
                    }
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(44)
                    color: Styles.color.white
                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.theme.scaleWidth(20)
                            verticalCenter: parent.verticalCenter
                        }

                        text: exportPage.selectedFileType
                        color: Styles.color.textDark
                        font.pixelSize: Styles.fontSize.item
                        font.bold: true
                    }
                    AppText {
                        anchors {
                            right: parent.right
                           rightMargin: Styles.theme.scaleWidth(15)
                            verticalCenter: parent.verticalCenter
                        }

                        text: "\uf03a"
                        font.family: Styles.font.awesome_6_pro_regular
                        font.pixelSize: Styles.theme.scaleHeight(18)
                        color: Styles.color.checkBoxBlack
                    }

                    MouseArea {
                        anchors.fill: parent
                        anchors.margins: -10
                        onClicked: {
                            console.log("File Type list clicked")
                            fileTypePopup.open()
                        }
                    }
                }
                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(1)
                    border.color: Styles.color.borderGray
                }

                Rectangle {
                    width: parent.width
                    height:Styles.theme.scaleHeight(30)
                    color:Styles.color.sectionBackground


                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.theme.scaleWidth(10)
                            verticalCenter: parent.verticalCenter
                        }

                        text: qsTr("Template")
                        color: Styles.color.dimGray
                        font.pixelSize: Styles.theme.scaleHeight(14)
                    }
                }
                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(44)
                    color: Styles.color.white
                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }
                        text: exportPage.selectedFileType === "PDF"?exportPage.selectedPdfTemplate:exportPage.selectedTemplate
                        color: Styles.color.textDark
                        font.pixelSize: Styles.fontSize.item
                        font.bold: true
                    }

                    AppText {
                        anchors {
                            right: parent.right
                            rightMargin: 15
                            verticalCenter: parent.verticalCenter
                        }

                        text: "\uf03a"
                        font.family: Styles.font.awesome_6_pro_regular
                        font.pixelSize: Styles.theme.scaleHeight(18)
                        color: Styles.color.checkBoxBlack
                    }
                    MouseArea {
                        anchors.fill: parent
                        anchors.margins: -10

                        onClicked: {
                            let fileType = exportPage.selectedFileType
                            console.log("Template list clicked. File Type:",fileType)
                            if (fileType === "PDF") {
                                exportPage.requestedTemplateType = "PDF"
                                exportPage.templatePopupRequested = true
                                AppInterface.analysis.getPDFTemplateList()
                            }
                            else if (fileType === "CSV") {
                                exportPage.requestedTemplateType = "CSV"
                                exportPage.templatePopupRequested = true
                                AppInterface.analysis.getExportTemplateList()
                            }
                            else if (fileType === "JSON") {
                                exportPage.requestedTemplateType = "JSON"
                                exportPage.templatePopupRequested = true
                                AppInterface.analysis.getExportTemplateList()
                            }
                        }
                    }
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(1)
                    border.color: Styles.color.borderGray
                }
                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(30)
                    color: Styles.color.sectionBackground

                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.theme.scaleWidth(10)
                            verticalCenter: parent.verticalCenter
                        }
                        text: qsTr("Files")
                        color: Styles.color.dimGray
                        font.pixelSize: Styles.theme.scaleHeight(14)
                    }
                }

                CustomCheckBox {
                    id: chkAimingImage
                    width: parent.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Aiming Image")
                    fontSize: Styles.fontSize.item
                    cbHeight: Styles.theme.scaleHeight(28)
                    checked: exportPage.aimingImage
                }
                Rectangle {
                    width: parent.width - 40
                    height: Styles.theme.scaleHeight(1)
                    anchors.horizontalCenter: parent.horizontalCenter
                    //anchors.top: fileNameText.bottom
                    anchors.topMargin: 15
                    border.color: Styles.color.borderGray
                }
                CustomCheckBox {
                    id: chkSampleImage
                    width: parent.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Sample Image")
                    fontSize: Styles.fontSize.item
                    cbHeight: Styles.theme.scaleHeight(28)
                    checked: exportPage.sampleImage
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(1)
                    border.color: Styles.color.borderGray
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(30)
                    color: Styles.color.sectionBackground


                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin:Styles.theme.scaleWidth(10)
                            verticalCenter:parent.verticalCenter
                        }
                        text: qsTr("Auto Export")
                        color: Styles.color.dimGray
                        font.pixelSize:Styles.theme.scaleHeight(14)
                    }
                }

                CustomCheckBox {
                    id: chkAutoExport
                    width: parent.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Auto Export")
                    fontSize: Styles.fontSize.item
                    cbHeight: Styles.theme.scaleHeight(28)
                    checked: exportPage.autoExport
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(30)
                    color: Styles.color.sectionBackground
                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.theme.scaleWidth(10)
                            verticalCenter: parent.verticalCenter
                        }
                        text: qsTr("File Name")
                        color: Styles.color.dimGray
                        font.pixelSize:Styles.theme.scaleHeight(14)
                    }
                }

                CustomRadioButton {
                    id: optDefault
                    width: parent.width
                    height:Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Default")
                    checked: exportPage.fileDefault
                }

                AppText {
                    width: parent.width
                    anchors.left: parent.left
                    anchors.leftMargin:Styles.theme.scaleWidth(60)
                    text:"File Name: Res-SN-yyyy-mm-dd-hh-mm-ss.pdf"
                    color: Styles.color.dimGray
                    font.pixelSize:Styles.theme.scaleHeight(13)
                }

                Rectangle {
                    width: parent.width - 40
                    height: Styles.theme.scaleHeight(1)
                    border.color: Styles.color.borderGray
                    anchors.horizontalCenter: parent.horizontalCenter
                }
                CustomRadioButton {
                    id: optCustom
                    width: parent.width
                    height:Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Custom")
                    checked: exportPage.fileCustom
                }


                Item {
                    width: 1
                    height: Styles.theme.scaleHeight(10)
                }
                TextField {
                    id: txtCustomFileName
                    width: parent.width - 40
                    height: Styles.theme.scaleHeight(40)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(40)
                    text: "ExportData"
                    font.bold: true
                    font.pixelSize: Styles.theme.scaleHeight(14)
                    color: Styles.color.pureBlack
                    enabled: optCustom.checked
                    background: Rectangle {
                        border.color: Styles.color.borderGray
                        color: Styles.color.white
                    }
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(30)
                    color: Styles.color.sectionBackground
                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.theme.scaleWidth(10)
                            verticalCenter: parent.verticalCenter
                        }
                        text: qsTr("Destination")
                        color: Styles.color.dimGray
                        font.pixelSize:Styles.theme.scaleHeight(14)
                    }
                }

                Rectangle {
                    id: destinationRow
                    width: parent.width
                    height: Styles.theme.scaleHeight(44)
                    color: Styles.color.white
                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.theme.scaleWidth(20)
                            verticalCenter: parent.verticalCenter
                        }
                        text: exportPage.selectedDestination
                        color: Styles.color.textDark
                        font.pixelSize: Styles.fontSize.item
                        font.bold:true
                    }
                    AppText {
                        anchors {
                            right: parent.right
                            rightMargin:15
                            verticalCenter: parent.verticalCenter
                        }
                        text:"\uf03a"
                        font.family: Styles.font.awesome_6_pro_regular
                        font.pixelSize:Styles.theme.scaleHeight(18)
                        color: Styles.color.checkBoxBlack
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            console.log("Destination clicked")
                            destinationPopup.open()
                        }
                    }
                }
            }
        }
    }
    Component.onCompleted: {

        AppInterface.analysis.getExportSettings()
        if (AppInterface.settings.exportSettings &&AppInterface.settings.exportSettings &&AppInterface.settings.exportSettings.export) {
            let exportData =AppInterface.settings.exportSettings.export
            exportPage.selectedFileType = exportData.fileType
            exportPage.selectedPdfTemplate = exportData.selectedPdfLayout
            exportPage.selectedTemplate =exportData.selectedTemplate
            exportPage.selectedDestination = exportData.selectedLocation
            if(exportData.locationList)
            {
                exportPage.destinationList = [
                            exportData.locationList.location1,
                            exportData.locationList.location2,
                            exportData.locationList.location3
                        ]
            }
            console.log("File Type:",exportPage.selectedFileType)
            console.log("PDF Template:",exportPage.selectedPdfTemplate)
            console.log("CSV/JSON Template:",exportPage.selectedTemplate)
            console.log("Destination:",exportPage.destinationList)
            exportPage.aimingImage =exportData.templateOverride.inlineImage
            exportPage.sampleImage =exportData.templateOverride.spectrum
            exportPage.autoExport =exportData.autoExport
            exportPage.fileCustom =exportData.fileName.custom
            exportPage.fileDefault =exportData.fileName.default
            exportPage.customFileName =exportData.fileName.customFileName

        }
    }

}
