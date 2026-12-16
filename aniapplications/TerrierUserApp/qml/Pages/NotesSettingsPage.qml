/**
 * @file      qml/Pages/NotesSettingsPage.qml
 * @brief     Settings page for test notes templates and note fields.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Terrier

SettingsPage {
    id: testInfoField
    objectName: "NotesPage"
    title: qsTr("Notes")

    /** @brief Maximum width of the field label column. */
    property int textWSize: Styles.theme.scaleWidth(180)
    /** @brief Extra vertical space below each field row. */
    property int bufferHeight: Styles.theme.scaleHeight(20)
    /** @brief Selected "notes required" option (none / pre-test / post-test / optional). */
    property int selectedTestIndex: -1
    /** @brief Index of the selected template in templateListInfo. */
    property int selectedTemplateIndex: -1
    /** @brief Number of fields of the optional template. */
    property int optionalTemplateCount: 0
    /** @brief Name of the selected notes template. */
    property string selectedTemplate: ""
    /** @brief Field labels of the current template. */
    property var testKeys: []
    /** @brief Field values of the current template. */
    property var testValues: []
    /** @brief Template names shown in the template drop-down. */
    property var templateListInfo: []
    /** @brief Field definitions of the current template. */
    property var testInfoData: []

    /** @brief Thin horizontal separator line. */
    component Line: Rectangle {
        width: parent ? parent.width : 1
        height: 1
        color: Styles.color.gainsboro
    }

    pageData: AppInterface.settings.notesSettings

    /** @brief Name of the entry that creates a template instead of selecting one. */
    readonly property string optionalEntry: qsTr("Create an optional template")
    /** @c true once the user picked a template in the drop-down. */
    property bool templatePicked: false
    /** @brief Field names and values as JSON right after loading the template. */
    property string loadedFields: ""

    /**
     * @brief Returns the template reference as received ("Name" or "Name-Name").
     * @return Stored reference, or "" if none was received.
     */
    function storedTemplate() {
        let settings = _pageDataOriginal.settings
        return (settings && settings.template) || ""
    }

    /**
     * @brief Checks whether a stored template reference means the given template.
     * @param name Template name from the list.
     * @return @c true if it matches.
     */
    function isStoredTemplate(name) {
        let stored = storedTemplate()
        return stored !== "" && (stored === name || stored === name + "-" + name || stored.split("-")[0] === name)
    }

    /** @brief Returns the choices made on the page, which are compared for changes. */
    function editedData() {
        return {
            "postTestEdit": chkPostTest.checked,
            "type": selectedTestIndex,
            "template": templatePicked && !isStoredTemplate(selectedTemplate) ? selectedTemplate : ""
        }
    }

    /**
     * @brief Checks whether the fields of the shown template were edited.
     * @return @c true if a field differs from the loaded template.
     */
    function fieldsEdited() {
        return selectedTestIndex !== 3 && loadedFields !== "" && JSON.stringify([testKeys, testValues]) !== loadedFields
    }

    /** @brief Checks for changed choices or edited template fields. */
    function dirty() {
        return _savedState !== "" && (JSON.stringify(editedData()) !== _savedState || fieldsEdited())
    }

    /** @brief Fills the page from the received notes settings. */
    onDataLoaded: {
        let type = _pageDataOriginal.settings ? _pageDataOriginal.settings.testInfoType : ""
        templatePicked = false
        selectedTestIndex = type === "Pre-Test Force Notes Entry" ? 0
                          : type === "Post-Test Force Notes Entry" ? 1
                          : type === "Optional Notes" ? 2 : 3
        loadTemplateList()
    }

    /** @brief Fills the template drop-down and selects the user's choice or the stored template. */
    function loadTemplateList() {
        let names = (AppInterface.settings.notesTemplateList || []).slice()
        if (selectedTestIndex === 2)
            names.push(optionalEntry)
        templateListInfo = names

        let index = templatePicked ? names.indexOf(selectedTemplate) : -1
        for (let i = 0; i < names.length && index < 0; i++) {
            if (isStoredTemplate(names[i]))
                index = i
        }
        selectedTemplateIndex = index
        templateDropDown.currentIndex = index

        let name = index >= 0 ? names[index] : ""
        // Reloading the same template would discard what the user typed.
        if (name === selectedTemplate && fieldsEdited())
            return
        selectedTemplate = name
        loadTestInfoTemplate(name)
    }

    ListModel {
        id: testData
    }

    Connections {
        target: AppInterface.settings
        function onNotesTemplateListChanged() { testInfoField.loadTemplateList() }
    }

    Connections {
        target: AppInterface.analysis
        function onNotesTemplateReceived(templateName, data) {
            if (templateName === testInfoField.selectedTemplate && !testInfoField.fieldsEdited())
                testInfoField.loadTestInfoTemplate(templateName)
        }
    }

    onSelectedTestIndexChanged: {
        if (_completed)
            loadTemplateList()
    }

    Column {
        anchors.fill: parent

        Header {
            id: header
            width: parent.width
            height: Styles.theme.scaleHeight(44)
            title: qsTr("Notes")
            titleIcon: Styles.icons.target
            backgroundColor: Styles.color.white
            textColor: Styles.color.pureBlack
            onBackClicked: {
                testInfoField.saveChanges()
                AppShell.pageManager.popAction()
            }
            onCloseClicked: {
                testInfoField.saveChanges()
                AppShell.pageManager.popAction()
            }
        }

        Flickable {
            id: pageFlickable

            width: parent.width
            height: parent.height - Styles.theme.scaleHeight(44)

            clip: true

            contentWidth: width
            contentHeight: pageContent.implicitHeight +
                          Styles.theme.scaleHeight(40)

            flickableDirection: Flickable.VerticalFlick
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
            }

        Column {
            id: pageContent
            width: parent.width
            spacing: Styles.theme.scaleHeight(10)
            topPadding: Styles.theme.scaleHeight(20)
            bottomPadding: Styles.theme.scaleHeight(20)

            CustomCheckBox {
                id: chkPostTest
                objectName: "NotesPage.PostTestCheckbox"
                width: parent.width - (Styles.theme.scaleWidth(40))
                height: Styles.theme.scaleHeight(44)
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Allow post-test edit")
                checked: verify(testInfoField._pageDataOriginal && testInfoField._pageDataOriginal.settings && testInfoField._pageDataOriginal.settings["Allow Post-test Edit"] === true, false)
            }

            Line {
                width: parent.width - (Styles.theme.scaleWidth(40))
                anchors.horizontalCenter: parent.horizontalCenter
            }

            Column {
                id: testInfoRadioButtonsColumn
                width: parent.width - (Styles.theme.scaleWidth(40))
                anchors.horizontalCenter: parent.horizontalCenter

                CustomRadioButton {
                    id: radioPreTestForceNotes
                    objectName: "NotesPage.PreTestForceNotesRadioButton"
                    text: qsTr("Pre-Test Force Notes Entry")
                    checked: testInfoField.selectedTestIndex === 0
                    height: Styles.theme.scaleHeight(44)
                    onClicked: {
                        testInfoField.selectedTestIndex = 0
                        AppInterface.analysis.refreshNotesList()
                    }
                }
                CustomRadioButton {
                    id: radioPostTestForceNotes
                    objectName: "NotesPage.PostTestForceNotesRadioButton"
                    text: qsTr("Post-Test Force Notes Entry")
                    checked: testInfoField.selectedTestIndex === 1
                    height: Styles.theme.scaleHeight(44)
                    onClicked: {
                        testInfoField.selectedTestIndex = 1
                        AppInterface.analysis.refreshNotesList()
                    }
                }
                CustomRadioButton {
                    id: radioOptional
                    objectName: "NotesPage.OptionalRadioButton"
                    text: qsTr("Optional Notes")
                    checked: testInfoField.selectedTestIndex === 2
                    height: Styles.theme.scaleHeight(44)
                    onClicked: {
                        testInfoField.selectedTestIndex = 2
                        AppInterface.analysis.refreshNotesList()
                    }
                }
                CustomRadioButton {
                    id: radioNone
                    objectName: "NotesPage.NoneRadioButton"
                    text: qsTr("None")
                    checked: testInfoField.selectedTestIndex === 3
                    height: Styles.theme.scaleHeight(44)
                    onClicked: {
                        testInfoField.selectedTestIndex = 3
                    }
                }
            }

            Column {
                id: forceTestInfo
                width: parent.width
                visible: testInfoField.selectedTestIndex === 0 || testInfoField.selectedTestIndex === 1 || testInfoField.selectedTestIndex === 2
                spacing: Styles.theme.scaleHeight(10)
                leftPadding: Styles.theme.scaleWidth(20)
                rightPadding: Styles.theme.scaleWidth(20)

                Line {
                    width: parent.width - parent.leftPadding - parent.rightPadding
                }

                AppText {
                    width: parent.width - parent.leftPadding - parent.rightPadding
                    text: qsTr("Select an option")
                    height: Styles.theme.scaleHeight(32)
                }

                ComboBox {
                    id: templateDropDown
                    objectName: "NotesPage.TemplateDropdown"
                    width: parent.width - parent.leftPadding - parent.rightPadding
                    model: testInfoField.templateListInfo
                    currentIndex: testInfoField.selectedTemplateIndex
                    height: Styles.theme.scaleHeight(44)
                    onActivated: function (index) {
                        testInfoField.saveChanges()
                        testInfoField.templatePicked = true
                        testInfoField.selectedTemplateIndex = index
                        testInfoField.selectedTemplate = testInfoField.templateListInfo[index]
                        testInfoField.loadTestInfoTemplate(testInfoField.selectedTemplate)
                    }
                    background: Rectangle {
                        color: Styles.color.dropDownClose
                        radius: Styles.theme.scaleHeight(4)
                    }
                    contentItem: AppText {
                        leftPadding: 12
                        text: templateDropDown.displayText
                        verticalAlignment: Text.AlignVCenter
                        color: Styles.color.textDark
                    }
                }

                    Column {
                        id: fieldsColumn
                        width: parent.width
                        spacing: Styles.theme.scaleHeight(10)

                        Repeater {
                            model: testData
                            delegate: Rectangle {
                                id: fieldRow
                                required property var model
                                required property int index

                                width: fieldsColumn.width
                                height: visible ? (testInfoRow.height + testInfoField.bufferHeight) : 0
                                color: Styles.color.transparent
                                objectName: "templateFields" + fieldRow.index
                                visible: testInfoField.selectedTemplate !== qsTr("Create an optional template")
                                Row {
                                    id: testInfoRow
                                    width: parent.width
                                    spacing: Styles.theme.scaleWidth(10)
                                    /** @brief Width of the field label. */
                                    property real labelWidth: Math.min(testInfoField.textWSize,width * 0.40)
                                    AppText {
                                        anchors.verticalCenter: testValueLoader.verticalCenter
                                        height: Styles.theme.scaleHeight(44)
                                        width: testInfoRow.labelWidth
                                        text: fieldRow.model.label
                                    }
                                    Loader {
                                        id: testValueLoader
                                        /**
                                         * @brief Emitted by the loaded field editor when its value changes.
                                         * @param text New field value.
                                         */
                                        signal dataChanged(var text)

                                        Connections {
                                            target: testValueLoader.item
                                            ignoreUnknownSignals: true
                                            function onValueEdited(text) {
                                                testValueLoader.dataChanged(text)
                                            }
                                        }
                                        width: parent.width - testInfoField.textWSize - parent.spacing
                                        sourceComponent: (fieldRow.model.dataType === "fixedList") ? dropDownField : (fieldRow.model.dataType === "autoInc") ? autoIncField : textField
                                        onLoaded: {
                                            if (item)
                                                item.width = width
                                            if (fieldRow.model.dataType === "fixedList") {
                                                item.model = fieldRow.model.values.split(",")
                                                let selI = 0
                                                for (let i = 0; i < item.model.length; i++) {
                                                    if (item.model[i] === fieldRow.model.defaultFixedListValue) {
                                                        selI = i
                                                        break
                                                    }
                                                }
                                                item.currentIndex = selI
                                            } else if (fieldRow.model.dataType === "autoInc") {
                                                item.text = String(testData.get(fieldRow.index).prefix)
                                                        + String(testData.get(fieldRow.index).start)
                                                        + String(testData.get(fieldRow.index).suffix)
                                            } else {
                                                item.text = fieldRow.model.values
                                            }
                                        }
                                        onDataChanged: function (text) {
                                            text = text.replace(/[\r\n]+/gm, "")
                                            if (text.indexOf(",") !== -1) {
                                                commaFound.open()
                                                text = text.replace(/[,]+/gm, " ")
                                            }
                                            if (fieldRow.model.dataType !== "fixedList")
                                                testData.setProperty(fieldRow.index, "values", text)
                                            else
                                                testData.setProperty(fieldRow.index, "defaultFixedListValue", text)
                                            testInfoField.testValues[fieldRow.index] = text
                                        }
                                    }
                                }
                            }
                        }

                        Repeater {
                            model: testInfoField.optionalTemplateCount
                            delegate: Rectangle {
                                id: optionalFieldRow
                                required property int index

                                width: fieldsColumn.width
                                height: visible ? (testInfoRowOptional.height + testInfoField.bufferHeight) : 0
                                objectName: "optionalFields" + index
                                visible: testInfoField.selectedTemplate === qsTr("Create an optional template")
                                color: Styles.color.powderBlue
                                radius: Styles.theme.scaleHeight(4)

                                Row {
                                    id: testInfoRowOptional
                                    width: parent.width
                                    spacing: Styles.theme.scaleWidth(10)
                                    anchors.verticalCenter: parent.verticalCenter

                                    TextField {
                                        id: txtKey
                                        width: (parent.width - parent.spacing) / 2
                                        height: Styles.theme.scaleHeight(44)
                                        horizontalAlignment: TextInput.AlignLeft
                                        maximumLength: 15
                                        inputMethodHints: Qt.ImhNoPredictiveText
                                        readOnly: !(testInfoField.templateListInfo[testInfoField.selectedTemplateIndex] === qsTr("Create an optional template"))
                                        text: testInfoField.testKeys[optionalFieldRow.index] !== undefined ? testInfoField.testKeys[optionalFieldRow.index] : ""
                                        color: Styles.color.textDark
                                        background: Rectangle {
                                            color: Styles.color.textLight
                                            border.color: txtKey.activeFocus ? Styles.color.highlight
                                                                             : Styles.color.tableRowSeparator
                                            border.width: 1
                                            radius: Styles.theme.scaleHeight(2)
                                        }
                                        onTextChanged: {
                                            if (optionalFieldRow.visible && txtKey.text.length > 0)
                                                testInfoField.testKeys[optionalFieldRow.index] = txtKey.text
                                        }
                                    }
                                    TextField {
                                        id: txtValue
                                        width: (parent.width - parent.spacing) / 2
                                        height: Styles.theme.scaleHeight(44)
                                        horizontalAlignment: TextInput.AlignRight
                                        maximumLength: 15
                                        text: testInfoField.testValues[optionalFieldRow.index] !== undefined ? testInfoField.testValues[optionalFieldRow.index] : ""
                                        color: Styles.color.textDark
                                        background: Rectangle {
                                            color: Styles.color.textLight
                                            border.color: txtValue.activeFocus ? Styles.color.highlight
                                                                               : Styles.color.tableRowSeparator
                                            border.width: 1
                                            radius: Styles.theme.scaleHeight(2)
                                        }
                                        onTextChanged: {
                                            if (optionalFieldRow.visible && txtValue.text.length > 0)
                                                testInfoField.testValues[optionalFieldRow.index] = txtValue.text
                                        }
                                    }
                                }
                            }
                        }
                    }
            }
        }
        }
    }

    Dialog {
        id: commaFound
        anchors.centerIn: parent
        modal: true
        title: qsTr("Invalid Character Found")
        standardButtons: Dialog.Ok
        Label {
            text: qsTr("A comma had been found, it is an invalid character, please remove it.")
            wrapMode: Text.WordWrap
            width: Styles.theme.scaleWidth(280)
            color: Styles.color.textDark
        }
    }

    Component {
        id: textField
        TextField {
            id: textKey
            width: templateDropDown.width * 0.5
            height: Styles.theme.scaleHeight(44)
            horizontalAlignment: TextInput.AlignRight
            placeholderText: qsTr("Text")
            color: Styles.color.textDark
            background: Rectangle {
                color: Styles.color.textLight
                border.color: textKey.activeFocus ? Styles.color.highlight
                                                  : Styles.color.tableRowSeparator
                border.width: 1
                radius: Styles.theme.scaleHeight(2)
            }
            /**
             * @brief Emitted when the user edits the value.
             * @param text New value.
             */
            signal valueEdited(var text)
            onTextEdited: textKey.valueEdited(textKey.text)
        }
    }

    Component {
        id: dropDownField
        ComboBox {
            id: fixedList
            width: templateDropDown.width * 0.5
            height: Styles.theme.scaleHeight(44)
            /**
             * @brief Emitted when the user picks a value.
             * @param text Selected value.
             */
            signal valueEdited(var text)
            onActivated: function (i) {
                fixedList.valueEdited(fixedList.model[i] !== undefined ? fixedList.model[i] : fixedList.currentText)
            }
            background: Rectangle {
                color: Styles.color.dropDownClose
                radius: Styles.theme.scaleHeight(4)
            }
            contentItem: AppText {
                leftPadding: 12
                text: fixedList.displayText
                verticalAlignment: Text.AlignVCenter
                color: Styles.color.textDark
            }
        }
    }

    Component {
        id: autoIncField
        TextField {
            width: templateDropDown.width * 0.5
            height: Styles.theme.scaleHeight(44)
            horizontalAlignment: TextInput.AlignRight
            readOnly: true
            placeholderText: qsTr("Text")
            color: Styles.color.textDark
            background: Rectangle {
                color: Styles.color.textLight
                border.color: Styles.color.tableRowSeparator
                border.width: 1
                radius: Styles.theme.scaleHeight(2)
            }
        }
    }

    /**
     * @brief Loads the fields of a template into the editor.
     * @param templateName Template name, or "Create an optional template" for a new one.
     */
    function loadTestInfoTemplate(templateName) {
        let obj = undefined
        let index = 0
        if (templateName !== qsTr("Create an optional template"))
            testInfoData = AppInterface.settings.activeNotesTemplate(templateName)

        testData.clear()
        testValues = []
        testKeys = []

        if (templateName !== qsTr("Create an optional template")) {
            for (let element in testInfoData) {
                let autoClear = false
                if (testInfoData[element].autoClear === null)
                    testInfoData[element].autoClear = false
                else if (testInfoData[element].autoClear === undefined)
                    testInfoData[element].autoClear = false
                else
                    autoClear = testInfoData[element].autoClear
                if (testInfoData[element].dataType === "fixedList") {
                    obj = {
                        label: testInfoData[element].label,
                        dataType: testInfoData[element].dataType,
                        values: testInfoData[element].fixedListValues.toString(),
                        fixedListValues: testInfoData[element].fixedListValues,
                        defaultFixedListValue: testInfoData[element].defaultFixedListValue,
                        autoClear: autoClear
                    }
                } else if (testInfoData[element].dataType === "autoInc") {
                    obj = {
                        label: testInfoData[element].label,
                        dataType: testInfoData[element].dataType,
                        values: String(testInfoData[element].prefix) + String(testInfoData[element].start) + String(testInfoData[element].suffix),
                        prefix: String(testInfoData[element].prefix),
                        start: testInfoData[element].start,
                        step: testInfoData[element].step,
                        suffix: String(testInfoData[element].suffix),
                        defaultFixedListValue: "",
                        autoClear: autoClear
                    }
                } else if (testInfoData[element].dataType === "text" || testInfoData[element].dataType === "barcode") {
                    obj = {
                        label: testInfoData[element].label,
                        dataType: testInfoData[element].dataType,
                        values: testInfoData[element].textValue,
                        defaultFixedListValue: "",
                        autoClear: autoClear
                    }
                }
                testData.append(obj)
                if (selectedTestIndex !== 3) {
                    testKeys[index] = testInfoData[element].label
                    testValues[index] = obj.values
                    if (testInfoData[element].dataType === "fixedList")
                        testValues[index] = obj.defaultFixedListValue
                    index++
                }
            }
            optionalTemplateCount = index
        } else {
            testInfoData = []
            for (let i = 0; i < 6; i++) {
                testKeys[i] = "Note " + (i + 1)
                testValues[i] = ""
                obj = { dataType: "text" }
                testData.append(obj)
                testInfoData.push(obj)
            }
            optionalTemplateCount = 6
        }
        loadedFields = JSON.stringify([testKeys, testValues])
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

    /** @brief Stores the edited notes settings and template and sends them to the middleware. */
    function doSave() {
        let creating = selectedTemplate === optionalEntry
        let templateName = creating ? "Optional" : selectedTemplate
        if (selectedTestIndex !== 3 && (creating || fieldsEdited())) {
            let templateObj = []
            for (let i = 0; i < testKeys.length; i++) {
                let obj = undefined
                let autoClear = false
                if (testInfoData[i].autoClear !== null && testInfoData[i].autoClear !== undefined)
                    autoClear = testInfoData[i].autoClear
                if (testInfoData[i].dataType === "fixedList") {
                    obj = {
                        label: testKeys[i],
                        dataType: "fixedList",
                        defaultFixedListValue: testValues[i],
                        fixedListValues: testInfoData[i].fixedListValues,
                        autoClear: autoClear
                    }
                } else if (testInfoData[i].dataType === "autoInc") {
                    obj = {
                        label: testKeys[i],
                        dataType: "autoInc",
                        start: testInfoData[i].start,
                        step: testInfoData[i].step,
                        prefix: testInfoData[i].prefix,
                        suffix: testInfoData[i].suffix,
                        autoClear: autoClear
                    }
                } else if (testInfoData[i].dataType === "text") {
                    obj = {
                        label: testKeys[i],
                        dataType: "text",
                        textValue: testValues[i],
                        autoClear: autoClear
                    }
                } else if (testInfoData[i].dataType === "barcode") {
                    obj = {
                        label: testKeys[i],
                        dataType: "barcode",
                        textValue: testValues[i],
                        autoClear: autoClear
                    }
                }
                templateObj.push(obj)
            }
            if (templateObj.length > 0) {
                let optionalObj = { "optionalTemplate": templateObj, "templateName": templateName }
                AppInterface.analysis.updateTestInfoTemplate(optionalObj)
            }
        }

        let settings = {
            "Allow Post-test Edit": chkPostTest.checked,
            "testInfoType": ["Pre-Test Force Notes Entry", "Post-Test Force Notes Entry", "Optional Notes", "None"][selectedTestIndex],
            "Force Notes Entry": {
                "Post-test": selectedTestIndex === 1,
                "Pre-test": selectedTestIndex === 0,
                "enabled": selectedTestIndex === 0 || selectedTestIndex === 1
            },
            // Without a new choice the stored reference is sent back unchanged, never an empty one.
            "template": templatePicked && templateName !== "" ? templateName : storedTemplate()
        }
        loadedFields = JSON.stringify([testKeys, testValues])
        AppInterface.settings.notesSettings = { "settings": settings }
        AppInterface.analysis.setNotesSettings({ "testInfo": { "settings": settings } })
    }

    Component.onCompleted: {
        AppInterface.analysis.refreshNotesSettings()
        AppInterface.analysis.refreshNotesList()
    }
}
