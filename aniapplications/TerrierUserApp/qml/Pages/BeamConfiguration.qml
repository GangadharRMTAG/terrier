/**
 * @file      qml/Pages/BeamConfiguration.qml
 * @brief     Settings page for beam test times, method options, and test end conditions.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Terrier

SettingsPage {
    id: beamConfigurationPage
    objectName: "BeamPage"
    title: qsTr("Test Times")

    /** @brief Shows the per-beam enable column (soil methods only). */
    property bool hasSelectColumn: (_methodFamily === "soil")
    /** @brief Selected alloy / alloy plus beam option (display name). */
    property string selectedAlloyOption: ""
    /** @brief Selected precious metal beam option (display name). */
    property string selectedPMOption: ""
    /** @brief Whether the third beam is enabled (GeoChem 3 methods). */
    property bool gc3Option3rdBeamEnable: originalCfg.gc3Options
                                          ? beamConfigurationPage.originalCfg.gc3Options.enable3rdBeam
                                          : false
    /** @brief Selected RoHS test end condition ("maxTime", "classification" or "actionLevel"). */
    property string selectedEndCondition: ""
    /** @brief Selected RoHS matrix option index (0 Auto, 1 Forced Polymer, 2 Forced Alloy). */
    property int selectedFactorIndex: 0

    /** @brief Beam configuration as loaded, used to initialise the controls. */
    property var originalCfg: _pageDataOriginal && _pageDataOriginal.beamConfiguration
                              ? _pageDataOriginal.beamConfiguration
                              : (_pageDataOriginal || {})
    /** @brief Option list models by method family. */
    property var models: {
        "alloyplus": alloyPlusModel,
        "rohs": rohsModel,
        "alloy": alloyModel,
        "preciousmetal": pmModel
    }
    /** @brief Method-specific option components by method family. */
    property var loaders: {
        "alloyplus": alloyPlusMethod,
        "alloy": alloyMethod,
        "rohs": rohsTestCondition,
        "rohsplus": rohsTestCondition,
        "preciousmetal": pmMethod,
        "geochem3": gc3Method
    }

    currentPageData: {
        "beamConfiguration": {
            "beams": table.tableData,
            "testEnd": selectedEndCondition,
            "alloyPlusOptions": (_methodFamily === "alloyplus"
                                 || _methodFamily === "alloy") ? {
                                                                     "singleBeamNoLE": selectedAlloyOption === alloyPlusModel.get(0).name,
                                                                     "singleBeamWithLE": selectedAlloyOption === alloyPlusModel.get(1).name,
                                                                     "twoBeamsAlways": selectedAlloyOption === alloyPlusModel.get(2).name,
                                                                     "smartSort": selectedAlloyOption === alloyPlusModel.get(3).name
                                                                 } : undefined,
            "rohsPlusOptions": (_methodFamily === "rohsplus"
                                || _methodFamily === "rohs") ? {
                                                                   "Auto": selectedFactorIndex === 0,
                                                                   "ForcePolymer": selectedFactorIndex === 1,
                                                                   "ForceAlloy": selectedFactorIndex === 2
                                                               } : undefined,
            "pmOptions": (_methodFamily === "preciousmetal") ? {
                                                                   "singleBeamNoLE": selectedPMOption === pmModel.get(0).name,
                                                                   "singleBeamWithLE": selectedPMOption === pmModel.get(1).name
                                                               } : undefined,
            "gc3Options": (_methodFamily === "geochem3") ? {
                                                               "enable3rdBeam": gc3Option3rdBeamEnable
                                                           } : undefined
        }
    }

    pageData: AppInterface.settings.beamConfiguration

    ListModel {
        id: rohsModel
        ListElement { name: qsTr("Auto") }
        ListElement { name: qsTr("Forced Polymer") }
        ListElement { name: qsTr("Forced Alloy") }
    }

    ListModel {
        id: alloyPlusModel
        ListElement { name: qsTr("Single beam - no LE"); settingName: "singleBeamNoLE" }
        ListElement { name: qsTr("Single beam - with LE"); settingName: "singleBeamWithLE" }
        ListElement { name: qsTr("Two beams always"); settingName: "twoBeamsAlways" }
        ListElement { name: qsTr("SmartSort"); settingName: "smartSort" }
    }

    ListModel {
        id: alloyModel
        ListElement { name: qsTr("Single beam - no LE"); settingName: "singleBeamNoLE" }
        ListElement { name: qsTr("Single beam - with LE"); settingName: "singleBeamWithLE" }
    }

    ListModel {
        id: pmModel
        ListElement { name: qsTr("Single beam - no LE"); settingName: "singleBeamNoLE" }
        ListElement { name: qsTr("Single beam - with LE"); settingName: "singleBeamWithLE" }
    }

    onDataLoaded: {
        table.tableData = JSON.parse(JSON.stringify(originalCfg.beams || []))
        let rohs = originalCfg.rohsPlusOptions
        if (rohs) {
            if (rohs.Auto === true)
                selectedFactorIndex = 0
            else if (rohs.ForcePolymer === true)
                selectedFactorIndex = 1
            else if (rohs.ForceAlloy === true)
                selectedFactorIndex = 2
        }
        selectedEndCondition = originalCfg.testEnd || ""
    }

    /** @brief Stores the edited beam configuration and sends it to the middleware. */
    function doSave() {
        let cfg = beamConfigurationPage.currentPageData.beamConfiguration
        if (cfg && cfg.beams) {
            AppInterface.settings.beamConfiguration = cfg
            AppInterface.analysis.setBeamConfiguration(cfg)
        }
    }

    Component.onCompleted: AppInterface.analysis.refreshBeamConfiguration()

    Column {
        anchors.fill: parent

        Header {
            id: header
            width: parent.width
            height: Styles.theme.scaleHeight(44)
            title: qsTr("Test Times")
            titleIcon: Styles.icons.target
            backgroundColor: Styles.color.white
            textColor: Styles.color.pureBlack
            onBackClicked: {
                beamConfigurationPage.saveChanges()
                AppShell.pageManager.popAction()
            }
            onCloseClicked: {
                beamConfigurationPage.saveChanges()
                AppShell.pageManager.popAction()
            }
        }

        Flickable {
            width: parent.width
            height: parent.height - Styles.size.titleBarHeight
            contentHeight: col.height + Styles.theme.scaleHeight(20)
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: col
                width: parent.width
                topPadding: Styles.theme.scaleHeight(20)
                spacing: Styles.theme.scaleHeight(15)

                Rectangle {
                    anchors {
                        left: parent.left
                        right: parent.right
                        leftMargin: Styles.theme.scaleWidth(20)
                        rightMargin: Styles.theme.scaleWidth(20)
                    }
                    height: Styles.theme.scaleHeight(44)
                    color: Styles.color.tableHeaderBackground

                    Row {
                        anchors.fill: parent
                        AppText {
                            visible: beamConfigurationPage.hasSelectColumn
                            width: visible ? parent.width * 0.2 : 0
                            height: parent.height
                            text: qsTr("Select")
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            color: Styles.color.textDark
                        }
                        AppText {
                            width: beamConfigurationPage.hasSelectColumn ? parent.width * 0.4 : parent.width * 0.5
                            height: parent.height
                            text: qsTr("Beam")
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            color: Styles.color.textDark
                        }
                        AppText {
                            width: beamConfigurationPage.hasSelectColumn ? parent.width * 0.2 : parent.width * 0.25
                            height: parent.height
                            text: qsTr("Min")
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            color: Styles.color.textDark

                        }
                        AppText {
                            width: beamConfigurationPage.hasSelectColumn ? parent.width * 0.2 : parent.width * 0.25
                            height: parent.height
                            text: qsTr("Max")
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            color: Styles.color.textDark

                        }
                    }
                }

                Column {
                    id: table
                    /** @brief Editable beam rows: {beam, min, max, enabled}. */
                    property var tableData: []
                    anchors {
                        left: parent.left
                        right: parent.right
                        leftMargin: Styles.theme.scaleWidth(20)
                        rightMargin: Styles.theme.scaleWidth(20)
                    }
                    spacing: 0

                    /**
                     * @brief Updates one field of a beam row (min/max are parsed as integers).
                     * @param row Row index.
                     * @param field Field name ("min", "max" or "enabled").
                     * @param value New value.
                     */
                    function setBeamValue(row, field, value) {
                        let rows = tableData.slice()
                        let beam = {}
                        let src = rows[row]
                        for (let k in src)
                            beam[k] = src[k]
                        if (field === "min" || field === "max")
                            beam[field] = parseInt(value, 10) || 0
                        else
                            beam[field] = value
                        rows[row] = beam
                        tableData = rows
                    }

                    Repeater {
                        model: table.tableData
                        Rectangle {
                            id: beamRow
                            required property var modelData
                            required property int index

                            width: table.width
                            color: Styles.theme.pageBackground
                            height: Styles.theme.scaleHeight(44)

                            Row {
                                anchors.fill: parent
                                Item {
                                    visible: beamConfigurationPage.hasSelectColumn
                                    width: visible ? parent.width * 0.2 : 0
                                    height: parent.height
                                    CustomCheckBox {
                                        anchors.centerIn: parent
                                        width: parent.width
                                        text: ""
                                        checked: beamRow.modelData.enabled !== false
                                        onClicked: table.setBeamValue(beamRow.index, "enabled", checked)
                                    }
                                }
                                AppText {
                                    width: beamConfigurationPage.hasSelectColumn ? parent.width * 0.4 : parent.width * 0.5
                                    height: parent.height
                                    text: beamRow.modelData.beam
                                    font.bold: true
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    color: Styles.color.textDark

                                }
                                TextField {
                                    id: minField
                                    width: beamConfigurationPage.hasSelectColumn ? parent.width * 0.2 : parent.width * 0.25
                                    height: parent.height * 0.7
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: String(beamRow.modelData.min)
                                    horizontalAlignment: Text.AlignHCenter
                                    inputMethodHints: Qt.ImhDigitsOnly
                                    validator: IntValidator { bottom: 0; top: 999 }
                                    font.pixelSize: Styles.fontSize.item
                                    color: Styles.color.textDark
                                    background: Rectangle {
                                        color: Styles.color.transparent
                                        border.color: minField.activeFocus ? Styles.color.highlight
                                                                           : Styles.color.tableRowSeparator
                                        border.width: 1
                                        radius: 2
                                    }
                                    onEditingFinished: if (text !== String(beamRow.modelData.min)) table.setBeamValue(beamRow.index, "min", text)
                                }
                                TextField {
                                    id: maxField
                                    width: beamConfigurationPage.hasSelectColumn ? parent.width * 0.2 : parent.width * 0.25
                                    height: parent.height * 0.7
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: String(beamRow.modelData.max)
                                    horizontalAlignment: Text.AlignHCenter
                                    inputMethodHints: Qt.ImhDigitsOnly
                                    validator: IntValidator { bottom: 0; top: 999 }
                                    font.pixelSize: Styles.fontSize.item
                                    color: Styles.color.textDark
                                    background: Rectangle {
                                        color: Styles.color.transparent
                                        border.color: maxField.activeFocus ? Styles.color.highlight
                                                                           : Styles.color.tableRowSeparator
                                        border.width: 1
                                        radius: 2
                                    }
                                    onEditingFinished: if (text !== String(beamRow.modelData.max)) table.setBeamValue(beamRow.index, "max", text)
                                }
                            }
                            Rectangle {
                                anchors.bottom: parent.bottom
                                width: parent.width
                                height: 1
                                color: Styles.color.tableRowSeparator
                            }
                        }
                    }
                }

                AppText {
                    visible: table.tableData.length === 0
                    anchors.left: parent.left
                    anchors.leftMargin: Styles.theme.scaleWidth(20)
                    text: qsTr("No beam configuration loaded")
                    color: Styles.color.textDim
                    height: Styles.item.height
                }

                Loader {
                    sourceComponent: rohsMethod
                    visible: String(beamConfigurationPage._methodFamily).indexOf("rohs") !== -1
                    width: parent.width
                }

                Loader {
                    sourceComponent: beamConfigurationPage.loaders[beamConfigurationPage._methodFamily]
                    width: parent.width
                }
            }
        }
    }

    Component {
        id: rohsMethod
        Rectangle {
            height: rohsDropdown.height
            width: beamConfigurationPage.width
            color: Styles.color.transparent
            visible: beamConfigurationPage._methodFamily === "rohs"
                     || beamConfigurationPage._methodFamily === "rohsplus"
            objectName: "BeamPage.RohsSection"
            ComboBox {
                id: rohsDropdown
                objectName: "BeamPage.RohsSection.RohsDropDown"
                anchors {
                    left: parent.left
                    right: parent.right
                    margins: Styles.theme.scaleWidth(20)
                }
                model: rohsModel
                textRole: "name"
                currentIndex: beamConfigurationPage.selectedFactorIndex
                height: Styles.theme.scaleHeight(44)
                onActivated: function(i) { beamConfigurationPage.selectedFactorIndex = i }
                background: Rectangle { color: Styles.color.dropDownClose; radius: 4 }
                contentItem: AppText {
                    leftPadding: 12
                    text: rohsDropdown.displayText
                    verticalAlignment: Text.AlignVCenter
                    color: Styles.color.textDark
                }
            }
        }
    }

    Component {
        id: alloyPlusMethod
        Rectangle {
            id: alloyPlusSection
            height: colRepeater.height
            width: beamConfigurationPage.width
            color: Styles.color.transparent
            objectName: "BeamPage.AlloyPlusSection"
            visible: beamConfigurationPage._methodFamily === "alloyplus"
            Column {
                id: colRepeater
                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    leftMargin: Styles.theme.scaleWidth(20)
                }
                spacing: Styles.theme.scaleHeight(15)
                ButtonGroup { id: alloyPlusOptionGroup }
                Repeater {
                    model: beamConfigurationPage.models["alloyplus"]
                    delegate: CustomRadioButton {
                        id: alloyPlusOption
                        required property string name
                        required property string settingName

                        objectName: "BeamPage.AlloyPlusSection." + settingName + "RadioButton"
                        anchors { left: parent.left; leftMargin: Styles.theme.scaleWidth(20) }
                        text: name
                        checked: beamConfigurationPage.originalCfg.alloyPlusOptions
                                 ? beamConfigurationPage.originalCfg.alloyPlusOptions[settingName]
                                 : false
                        ButtonGroup.group: alloyPlusOptionGroup
                        onCheckedChanged: {
                            if (alloyPlusOption.checked)
                                beamConfigurationPage.selectedAlloyOption = alloyPlusOption.name
                        }
                    }
                }
            }
        }
    }

    Component {
        id: alloyMethod
        Rectangle {
            height: colRepeater.height
            width: beamConfigurationPage.width
            color: Styles.color.transparent
            visible: beamConfigurationPage._methodFamily === "alloy"
            objectName: "BeamPage.AlloySection"
            Column {
                id: colRepeater
                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    leftMargin: Styles.theme.scaleWidth(20)
                }
                spacing: Styles.theme.scaleHeight(15)
                ButtonGroup { id: alloyOptionGroup }
                Repeater {
                    model: beamConfigurationPage.models["alloy"]
                    delegate: CustomRadioButton {
                        id: alloyOption
                        required property string name
                        required property string settingName

                        objectName: "BeamPage.AlloySection." + settingName + "RadioButton"
                        anchors { left: parent.left; leftMargin: Styles.theme.scaleWidth(20) }
                        text: name
                        checked: beamConfigurationPage.originalCfg.alloyPlusOptions
                                 ? beamConfigurationPage.originalCfg.alloyPlusOptions[settingName]
                                 : false
                        ButtonGroup.group: alloyOptionGroup
                        onCheckedChanged: {
                            if (alloyOption.checked)
                                beamConfigurationPage.selectedAlloyOption = alloyOption.name
                        }
                    }
                }
            }
        }
    }

    Component {
        id: pmMethod
        Rectangle {
            height: colRepeater.height
            width: beamConfigurationPage.width
            color: Styles.color.transparent
            visible: beamConfigurationPage._methodFamily === "preciousmetal"
            objectName: "BeamPage.pmSection"
            Column {
                id: colRepeater
                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    leftMargin: Styles.theme.scaleWidth(20)
                }
                spacing: Styles.theme.scaleHeight(15)
                ButtonGroup { id: pmOptionGroup }
                Repeater {
                    model: beamConfigurationPage.models["preciousmetal"]
                    delegate: CustomRadioButton {
                        id: pmOption
                        required property string name
                        required property string settingName

                        objectName: "BeamPage.pmSection." + settingName + "RadioButton"
                        anchors { left: parent.left; leftMargin: Styles.theme.scaleWidth(20) }
                        text: name
                        checked: beamConfigurationPage.originalCfg.pmOptions
                                 ? beamConfigurationPage.originalCfg.pmOptions[settingName]
                                 : false
                        ButtonGroup.group: pmOptionGroup
                        onCheckedChanged: {
                            if (pmOption.checked)
                                beamConfigurationPage.selectedPMOption = pmOption.name
                        }
                    }
                }
            }
        }
    }

    Component {
        id: rohsTestCondition
        Rectangle {
            height: colRepeater.height
            width: beamConfigurationPage.width
            color: Styles.color.transparent
            objectName: "BeamPage.RohsTestSection"
            Column {
                id: colRepeater
                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    leftMargin: Styles.theme.scaleWidth(20)
                }
                spacing: Styles.theme.scaleHeight(15)
                AppText { text: qsTr("Test end condition") }
                ButtonGroup { id: rohsTestConditionOptionGroup }
                CustomRadioButton {
                    text: qsTr("Maximum Time")
                    objectName: "BeamPage.RohsTestSection.MaxTimeRadioButton"
                    ButtonGroup.group: rohsTestConditionOptionGroup
                    checked: beamConfigurationPage.originalCfg.testEnd === "maxTime"
                    onCheckedChanged: {
                        if (checked)
                            beamConfigurationPage.selectedEndCondition = "maxTime"
                    }
                }
                CustomRadioButton {
                    text: qsTr("Classification")
                    objectName: "BeamPage.RohsTestSection.ClassificationRadioButton"
                    ButtonGroup.group: rohsTestConditionOptionGroup
                    checked: beamConfigurationPage.originalCfg.testEnd === "classification"
                    onCheckedChanged: {
                        if (checked)
                            beamConfigurationPage.selectedEndCondition = "classification"
                    }
                }
                CustomRadioButton {
                    text: qsTr("Action Level")
                    objectName: "BeamPage.RohsTestSection.ACtionLevelRadioButton"
                    ButtonGroup.group: rohsTestConditionOptionGroup
                    checked: beamConfigurationPage.originalCfg.testEnd === "actionLevel"
                    onCheckedChanged: {
                        if (checked)
                            beamConfigurationPage.selectedEndCondition = "actionLevel"
                    }
                }
            }
        }
    }

    Component {
        id: gc3Method
        Rectangle {
            height: colRepeater.height
            width: beamConfigurationPage.width
            color: Styles.color.transparent
            objectName: "BeamPage.GC3Section"
            Column {
                id: colRepeater
                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    leftMargin: Styles.theme.scaleWidth(20)
                }
                spacing: Styles.theme.scaleHeight(15)
                CustomCheckBox {
                    anchors {
                        left: parent.left
                        leftMargin: Styles.theme.scaleWidth(20)
                        right: parent.right
                    }
                    checked: beamConfigurationPage.originalCfg.gc3Options
                             ? beamConfigurationPage.originalCfg.gc3Options.enable3rdBeam
                             : false
                    text: qsTr("Enable Beam 3")
                    onCheckedChanged: beamConfigurationPage.gc3Option3rdBeamEnable = checked
                }
            }
        }
    }
}
