/**
 * @file      qml/Pages/MethodDisplay.qml
 * @brief     Settings page for method display options.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Terrier

SettingsPage {
    id: methodDisplayPage
    objectName: "MethodDisplayPage"
    title: qsTr("Method Display")

    /** @brief Disables flicking while a value is being adjusted. */
    property bool preventScroll: false
    pageData: AppInterface.settings.methodDisplay
    currentPageData: JSON.parse(JSON.stringify(_pageDataOriginal))

    /** @brief Stores the edited method display settings and sends them to the middleware. */
    function doSave() {
        if (!methodDisplayPage.currentPageData)
            return

        AppInterface.settings.methodDisplay = methodDisplayPage.currentPageData
        AppInterface.analysis.setMethodDisplay(AppInterface.settings.methodDisplay)
    }

    Component.onCompleted : AppInterface.analysis.refreshMethodDisplay()

    Column {
        anchors.fill: parent

        Header {
            width: parent.width
            title: qsTr("Methods Display")
            titleIcon: Styles.icons.target
            backgroundColor: Styles.color.white
            textColor: Styles.color.pureBlack
            onBackClicked: {
                methodDisplayPage.saveChanges()
                AppShell.pageManager.popAction()
            }
            onCloseClicked: {
                methodDisplayPage.saveChanges()
                AppShell.pageManager.popAction()
            }
        }

        Flickable {
            id: flickable
            width: parent.width
            height: parent.height - Styles.theme.scaleHeight(44)
            contentWidth: contentColumn.width
            contentHeight: contentColumn.height + Styles.item.topMargin
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            flickableDirection: Flickable.VerticalFlick

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
            }

            Column {
                id: contentColumn
                width: flickable.width
                topPadding: Styles.theme.scaleHeight(20)
                spacing: 0

                CustomCheckBox {
                    id: chkshowChemistry
                    objectName: "MethodDisplayPage.ChemistryCheckbox"
                    width: contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Show chemistry")
                    visible: methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.hideChemistry !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked: methodDisplayPage._pageDataOriginal && Number(methodDisplayPage._pageDataOriginal.hideChemistry || 0) === 0
                    onCheckStateChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        if (methodDisplayPage._pageDataOriginal &&methodDisplayPage._pageDataOriginal.hideChemistry !== undefined) {
                            currentPageData.hideChemistry = checked ? 0 : 1
                        }
                    }
                }

                Separator {
                    visible: chkshowChemistry.visible
                }

                CustomCheckBox {
                    id: chkshowUncertainty
                    objectName: "MethodDisplayPage.UncertaintyCheckbox"
                    width: contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Show uncertainty")
                    visible:methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showUncertainty !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked: methodDisplayPage._pageDataOriginal &&Number(methodDisplayPage._pageDataOriginal.showUncertainty || 0) === 1
                    enabled: chkshowChemistry.checked
                    onCheckStateChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showUncertainty = checked ? 1 : 0
                    }
                }

                Separator {
                    visible: chkshowUncertainty.visible
                }

                CustomCheckBox {
                    id: chkshowEstimatedLOD
                    objectName: "MethodDisplayPage.EstimatedLODCheckbox"
                    width: contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Show estimated LOD")
                    visible: methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showEstimatedLOD !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked:methodDisplayPage._pageDataOriginal &&Number(methodDisplayPage._pageDataOriginal.showEstimatedLOD || 0) === 1
                    enabled:chkshowChemistry.checked
                    onCheckStateChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showEstimatedLOD = checked ? 1 : 0
                    }
                }

                Separator {
                    visible: chkshowEstimatedLOD.visible
                }

                SettingSpinRow {
                    id: spinNSigma

                    label: qsTr("Display nSigma")
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    visible: methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.displaySigma !== undefined
                    value: methodDisplayPage.currentPageData &&methodDisplayPage.currentPageData.displaySigma !== undefined ? Number(methodDisplayPage.currentPageData.displaySigma) : 1
                    minimum: 1
                    maximum: 3
                    onValueChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.displaySigma = value
                    }
                }

                Separator {
                    visible: spinNSigma.visible
                }

                CustomCheckBox {
                    id: chkshowQuantityAbove10
                    objectName: "MethodDisplayPage.QtyAbove10Checkbox"
                    width: contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Show quantity above10")
                    visible:methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showQuantityAbove10 !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked: methodDisplayPage._pageDataOriginal && Number(methodDisplayPage._pageDataOriginal.showQuantityAbove10 || 0) === 1
                    onCheckStateChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showQuantityAbove10 = checked ? 1 : 0
                    }
                }

                Separator {
                    visible:
                        chkshowQuantityAbove10.visible
                }

                CustomCheckBox {
                    id: chkshowUserFactorName
                    objectName: "MethodDisplayPage.UserfactorCheckbox"
                    width: contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Show userfactor name")
                    visible: methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showUserFactorName !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked: methodDisplayPage._pageDataOriginal && Number( methodDisplayPage._pageDataOriginal.showUserFactorName || 0 ) === 1
                    onCheckStateChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showUserFactorName = checked ? 1 : 0
                    }
                }

                Separator {
                    visible:
                        chkshowUserFactorName.visible
                }

                CustomCheckBox {
                    id: chkshowPlateAlert
                    objectName: "MethodDisplayPage.PlateAlertCheckbox"
                    width: contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Show plate alert")
                    visible: methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showPlateAlert !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked: methodDisplayPage._pageDataOriginal && Number( methodDisplayPage._pageDataOriginal.showPlateAlert || 0 ) === 1

                    onCheckStateChanged: {

                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showPlateAlert = checked ? 1 : 0
                    }
                }

                Separator {
                    visible:
                        chkshowPlateAlert.visible
                }

                SettingTitleRow {
                    id: auKaratTitle
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Show Au Karat")
                    visible:methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showAuKaratOrFineness !== undefined
                }

                SettingRadioRow {
                    id: optNone
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    label:qsTr("None")
                    visible: auKaratTitle.visible
                    checked:methodDisplayPage._pageDataOriginal && Number(methodDisplayPage._pageDataOriginal.showAuKaratOrFineness || 0) === 0
                    onSelected: {
                        optNone.checked = true
                        optKarat.checked = false
                        optFineness.checked = false
                        if (methodDisplayPage.currentPageData)
                            methodDisplayPage.currentPageData.showAuKaratOrFineness = 0
                    }
                }

                SettingRadioRow {
                    id: optKarat
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    label:qsTr("Karat")
                    visible:auKaratTitle.visible
                    checked:methodDisplayPage._pageDataOriginal &&Number(methodDisplayPage._pageDataOriginal.showAuKaratOrFineness || 0) === 1
                    onSelected: {
                        optNone.checked = false
                        optKarat.checked = true
                        optFineness.checked = false
                        if (methodDisplayPage.currentPageData)
                            methodDisplayPage.currentPageData.showAuKaratOrFineness = 1
                    }
                }

                SettingRadioRow {
                    id: optFineness
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    label: qsTr("Fineness")
                    visible: auKaratTitle.visible
                    checked:methodDisplayPage._pageDataOriginal &&Number(methodDisplayPage._pageDataOriginal.showAuKaratOrFineness || 0) === 2
                    onSelected: {
                        optNone.checked = false
                        optKarat.checked = false
                        optFineness.checked = true
                        if (methodDisplayPage.currentPageData)
                            methodDisplayPage.currentPageData.showAuKaratOrFineness = 2
                    }
                }

                Separator {
                    visible: auKaratTitle.visible
                }

                SettingSpinRow {
                    id: spinAuKaratDecimal
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    label:qsTr("Au Karat decimal")
                    visible:methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showAuKaratDecimal !== undefined && optKarat.checked
                    value:methodDisplayPage.currentPageData && methodDisplayPage.currentPageData.showAuKaratDecimal !== undefined ? Number(methodDisplayPage.currentPageData.showAuKaratDecimal) : 0
                    minimum: 0
                    maximum: 3
                    onValueChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showAuKaratDecimal = value
                    }
                }

                Separator {
                    visible: spinAuKaratDecimal.visible
                }

                CustomCheckBox {
                    id: chkshowGMPassFailOptionOnly
                    objectName: "MethodDisplayPage.GMPassFailOptionOnlyCheckbox"
                    width: contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Show Pass/Fail option only")
                    visible: methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showGMPassFailOptionOnly !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked:methodDisplayPage._pageDataOriginal && Number(methodDisplayPage._pageDataOriginal.showGMPassFailOptionOnly || 0) === 1
                    onCheckStateChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showGMPassFailOptionOnly = checked ? 1 : 0
                    }
                }

                SettingRadioRow {
                    id: optGMPassFailOptionOnlyWithMatch
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    label: qsTr("With match setting")
                    visible:chkshowGMPassFailOptionOnly.visible && chkshowGMPassFailOptionOnly.checked
                    checked:methodDisplayPage._pageDataOriginal &&Number(methodDisplayPage._pageDataOriginal.showGMPassFailOptionOnlyWithMatchSettings || 0) === 1
                    onSelected: {
                        optGMPassFailOptionOnlyWithMatch.checked = true
                        optGMPassFailOptionOnlyWithoutMatch.checked = false
                        if (methodDisplayPage.currentPageData)
                            methodDisplayPage.currentPageData.showGMPassFailOptionOnlyWithMatchSettings = 1
                    }
                }

                SettingRadioRow {
                    id: optGMPassFailOptionOnlyWithoutMatch
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    label: qsTr("No match setting")
                    visible: chkshowGMPassFailOptionOnly.visible && chkshowGMPassFailOptionOnly.checked
                    checked:methodDisplayPage._pageDataOriginal &&Number(methodDisplayPage._pageDataOriginal.showGMPassFailOptionOnlyWithMatchSettings || 0) === 0
                    onSelected: {
                        optGMPassFailOptionOnlyWithMatch.checked = false
                        optGMPassFailOptionOnlyWithoutMatch.checked = true
                        if (methodDisplayPage.currentPageData)
                            methodDisplayPage.currentPageData.showGMPassFailOptionOnlyWithMatchSettings = 0
                    }
                }

                Separator {
                    visible: chkshowGMPassFailOptionOnly.visible
                }

                CustomCheckBox {
                    id: chkshowElapsedTime
                    objectName: "MethodDisplayPage.ElapsedTimeCheckbox"
                    width: contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Show elapsed time")
                    visible: methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showElapsedTime !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked: methodDisplayPage._pageDataOriginal && Number(methodDisplayPage._pageDataOriginal.showElapsedTime || 0) === 1
                    onCheckStateChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showElapsedTime = checked ? 1 : 0
                    }
                }

                Separator {
                    visible: chkshowElapsedTime.visible
                }

                CustomCheckBox {
                    id: chkshowPythonPluginResult
                    objectName: "MethodDisplayPage.PythonPluginResultCheckbox"
                    width: contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Show Plugin Result")
                    visible:methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showPythonPluginResult !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked: methodDisplayPage._pageDataOriginal && Number(methodDisplayPage._pageDataOriginal.showPythonPluginResult || 0) === 1
                    onCheckStateChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showPythonPluginResult = checked ? 1 : 0
                    }
                }

                Separator {
                    visible: chkshowPythonPluginResult.visible
                }

                CustomCheckBox {
                    id: chkshowDigitalIOStatus
                    objectName:"MethodDisplayPage.DigitalIOStatus"
                    width: contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text:qsTr("Show Digital IO Status")
                    visible:methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showDigitalIOStatus !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked:methodDisplayPage._pageDataOriginal && Number(methodDisplayPage._pageDataOriginal.showDigitalIOStatus || 0) === 1
                    onCheckStateChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showDigitalIOStatus = checked ? 1 : 0
                    }
                }

                Separator {
                    visible: chkshowDigitalIOStatus.visible
                }

                CustomCheckBox {
                    id: chkshowGPS
                    objectName:"MethodDisplayPage.GPS"
                    width: contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("Show GPS")
                    visible:methodDisplayPage._pageDataOriginal &&methodDisplayPage._pageDataOriginal.showGPS !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked:methodDisplayPage._pageDataOriginal && Number(methodDisplayPage._pageDataOriginal.showGPS || 0) === 1
                    onCheckStateChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showGPS = checked ? 1 : 0
                    }
                }

                Separator {
                    visible: chkshowGPS.visible
                }

                CustomCheckBox {
                    id: chkDisplayFullElementName
                    objectName:"MethodDisplayPage.DisplayFullElementNameCheckbox"
                    width:contentColumn.width - 20
                    height: Styles.theme.scaleHeight(44)
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text:qsTr("Display Full element name")
                    visible:methodDisplayPage._pageDataOriginal && methodDisplayPage._pageDataOriginal.showFullElementName !== undefined
                    fontSize: 18
                    cbHeight: 32
                    checked:methodDisplayPage._pageDataOriginal && Number(methodDisplayPage._pageDataOriginal.showFullElementName || 0) === 1
                    onCheckStateChanged: {
                        if (!methodDisplayPage.currentPageData)
                            return

                        methodDisplayPage.currentPageData.showFullElementName = checked ? 1 : 0
                    }
                }

                Separator {
                    visible: chkDisplayFullElementName.visible
                }

                Item {
                    width: 1
                    height: 30
                }
            }
        }
    }

    /** @brief Settings row with a label and a -/+ value spinner. */
    component SettingSpinRow: Item {
        id: spinRow
        /** @brief Row label. */
        property string label: ""
        /** @brief Current value. */
        property int value: 1
        /** @brief Smallest allowed value. */
        property int minimum: 1
        /** @brief Largest allowed value. */
        property int maximum: 3
        // Leaves the same margin on both sides; otherwise the scroll bar covers the right arrow.
        width: contentColumn.width - 2 * Styles.theme.scaleWidth(20)
        height: Styles.theme.scaleHeight(44)
        AppText {
            anchors {left: parent.left; verticalCenter: parent.verticalCenter}
            text: spinRow.label
            color:Styles.theme.darkShade
            font.pixelSize: Styles.fontSize.pageSection
        }

        Row {
            anchors {right: parent.right; verticalCenter: parent.verticalCenter}
            height: Styles.theme.scaleHeight(44)
            Rectangle {
                width: 45
                height: Styles.theme.scaleHeight(44)
                color: Styles.color.transparent
                Text {
                    anchors.centerIn: parent
                    text: "◀"
                    font.pixelSize: Styles.fontSize.header
                    color: spinRow.value > spinRow.minimum ? Styles.color.maxColor : Styles.color.minColor
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        if (spinRow.value > spinRow.minimum) {
                            spinRow.value--
                        }
                    }
                }
            }

            Rectangle {
                width: 1
                height: Styles.theme.scaleHeight(44)
                color: Styles.color.spinColor
            }

            Rectangle {
                width: 62
                height: Styles.theme.scaleHeight(44)
                color: Styles.color.transparent
                Text {
                    anchors.centerIn: parent
                    text: spinRow.value
                    font.pixelSize: Styles.fontSize.header
                    color: Styles.theme.darkShade
                    font.bold: true
                }
            }

            Rectangle {
                width: 1
                height: Styles.theme.scaleHeight(44)
                color: Styles.color.spinColor
            }

            Rectangle {
                width: 45
                height: Styles.theme.scaleHeight(44)
                color: Styles.color.transparent

                Text {
                    anchors.centerIn: parent
                    text: "▶"
                    font.pixelSize: Styles.fontSize.header
                    color:spinRow.value < spinRow.maximum ? Styles.color.maxColor : Styles.color.minColor
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        if (spinRow.value < spinRow.maximum) {
                            spinRow.value++
                        }
                    }
                }
            }
        }
    }

    /** @brief Settings row with a label and a radio indicator. */
    component SettingRadioRow: Item {
        id: radioRow
        /** @brief Row label. */
        property string label: ""
        /** @brief Whether the option is selected. */
        property bool checked: false
        /** @brief Emitted when the row is tapped. */
        signal selected()
        width: contentColumn.width
        height: Styles.theme.scaleHeight(44)
        Rectangle {
            width: Styles.theme.scaleWidth(28)
            height: Styles.theme.scaleHeight(28)
            radius: width / 2
            anchors {left: parent.left; leftMargin: 20; verticalCenter: parent.verticalCenter}
            color: Styles.color.transparent
            border.width: 3
            border.color:Styles.color.radioRowColor


            Rectangle {
                width: Styles.theme.scaleWidth(18)
                height: Styles.theme.scaleHeight(18)
                radius: 9
                anchors.centerIn: parent
                color: Styles.color.radioRow
                visible:radioRow.checked
            }
        }

        AppText {
            anchors {left: parent.left;leftMargin: 86;verticalCenter: parent.verticalCenter}
            text:radioRow.label
            color:Styles.theme.darkShade
            font.pixelSize: Styles.fontSize.pageSection
        }

        MouseArea {
            anchors.fill: parent
            onClicked:radioRow.selected()
        }
    }

    /** @brief Section title row. */
    component SettingTitleRow: Item {
        id: titleRow
        /** @brief Title text. */
        property string text: ""
        width: contentColumn.width
        height: Styles.theme.scaleHeight(44)
        AppText {
            anchors {left: parent.left; verticalCenter: parent.verticalCenter}
            text:titleRow.text
            color:Styles.theme.darkShade
            font.pixelSize: Styles.fontSize.pageSection
        }
    }

    /** @brief Thin horizontal separator line between rows. */
    component Separator: Rectangle {
        width: contentColumn.width - 40
        height: 1
        anchors.horizontalCenter: parent.horizontalCenter
        color: "#999999"
    }
}
