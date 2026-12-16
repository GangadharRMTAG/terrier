/**
 * @file      qml/Pages/UserFactorPage.qml
 * @brief     Settings page to select and view user factor tables.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import Terrier

SettingsPage {
    id: userFactor
    objectName: "UserFactorPage"
    title: qsTr("User Factors")

    anchors.fill: parent

    /** @brief Index of the selected user factor template. */
    property int selectedUserIndex: 0
    /** @brief Rows of the selected template: {element, factor, offset}. */
    property var tableData: []
    /** @c true once the user picked a template, which then becomes the active one on save. */
    property bool templatePicked: false

    // The analysis signal is used because it also reports a table equal to the previous one.
    Connections {
        target: AppInterface.analysis
        function onSampleRegionTableReceived(params) { userFactor.populateTable(params) }
    }

    Connections {
        target: AppInterface.settings
        function onCurrentUserFactorChanged() { userFactor.loadSelected() }
        function onUserFactorTemplateListChanged() { userFactor.loadSelected() }
    }

    /**
     * @brief Returns the name of the template selected in the drop-down.
     * @return Template name, or "" if none is selected.
     */
    function selectedName() {
        let list = AppInterface.settings.userFactorTemplateList || []
        return selectedUserIndex >= 0 && selectedUserIndex < list.length ? list[selectedUserIndex] : ""
    }

    /** @brief Returns the edited factor table, which is compared for changes. */
    function editedData() {
        return tableData
    }

    /**
     * @brief Checks whether the factors of the selected template were edited.
     * @return @c true if edited; always @c false before its table was received.
     */
    function tableEdited() {
        return _savedState !== "" && JSON.stringify(tableData) !== _savedState
    }

    /**
     * @brief Checks whether the user picked a template other than the active one.
     * @return @c true if the active template has to change.
     */
    function activeChanged() {
        return templatePicked && selectedName() !== "" && selectedName() !== AppInterface.settings.activeUserFactor
    }

    /** @brief Checks for edited factors or a newly picked template. */
    function dirty() {
        return tableEdited() || activeChanged()
    }

    /** @brief Selects the active template in the drop-down and requests its data. */
    function loadSelected() {
        // Keep the user's choice and edits when the answers arrive late.
        if (templatePicked || tableEdited())
            return
        let active = AppInterface.settings.activeUserFactor || ""
        let list = AppInterface.settings.userFactorTemplateList || []
        let idx = list.indexOf(active)
        if (idx >= 0) selectedUserIndex = idx
        if (active && list.length > 0)
            AppInterface.analysis.getUserFactorTemplate(active)
    }

    /**
     * @brief Fills tableData from a received table and takes it as the unchanged state.
     * @param table Message with "sample", directly or below the template name.
     */
    function populateTable(table) {
        if (tableEdited())
            return
        let sample = table ? (table["sample"] || (table[selectedName()] || {})["sample"]) : undefined
        if (!sample)
            return
        let arr = []
        for (let i = 0; i < sample.length; i++) {
            let it = sample[i]
            arr.push({
                         element: it["element"] || "",
                         factor:  parseFloat(it["factor"] ?? 1),
                         offset:  parseFloat(it["offset"] ?? 0)
                     })
        }
        tableData = arr
        markUnchanged()
    }

    /**
     * @brief Selects a template and requests its data.
     * @param index Index in the template list.
     */
    function selectTemplate(index) {
        templatePicked = true
        selectedUserIndex = index
        // Not loaded until the table of this template arrives.
        _savedState = ""
        tableData = []
        AppInterface.analysis.getUserFactorTemplate((AppInterface.settings.userFactorTemplateList || [])[index])
    }

    Component.onCompleted: {
        AppInterface.analysis.refreshUserFactorsTemplateList()
        AppInterface.analysis.refreshActiveUserFactor()
        loadSelected()
    }

    Rectangle {
        anchors.fill: parent
        color: "transparent"

        Header {
            id: headerRect
            width: parent.width
            title: qsTr("User Factor")
            titleIcon: Styles.icons.target
            backgroundColor: Styles.color.white
            textColor: Styles.color.pureBlack
            onBackClicked: {
                userFactor.saveChanges()
                AppShell.pageManager.popAction()
            }
            onCloseClicked: {
                userFactor.saveChanges()
                AppShell.pageManager.popAction()
            }
        }

        Column {
            id: mainColumn
            anchors {
                left: parent.left; right: parent.right; top: headerRect.bottom
                margins: Styles.item.leftMargin
            }

            width: parent.width
            spacing: Styles.theme.scaleHeight(12)

            CustomDropdown {
                id: userDropdown
                width: parent.width
                height: Styles.theme.scaleHeight(48)
                isArrow: true
                showUser: false
                model: AppInterface.settings.userFactorTemplateList || []
                currentIndex: userFactor.selectedUserIndex
                onActivated: (index) => {
                                 if (userFactor.tableEdited())
                                     userFactor.saveChanges()
                                 userFactor.selectTemplate(index)
                             }
            }

            Rectangle {
                id: tableWrapper
                width: parent.width
                height: userFactor.height - mainColumn.y - mainColumn.anchors.margins
                        - userDropdown.height - mainColumn.spacing * 2
                radius: 4
                color: Styles.theme.cardBackground
                border.color: Styles.color.inputBorder
                border.width: 1
                clip: true

                Column {
                    anchors.fill: parent

                    Rectangle {
                        id: headerRow
                        width: tableWrapper.width
                        height: Styles.theme.scaleHeight(36)
                        color: Styles.color.tableHeaderBackground

                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: Styles.theme.scaleWidth(8)
                            anchors.rightMargin: Styles.theme.scaleWidth(8)

                            AppText {
                                width: parent.width * 0.25; height: parent.height
                                text: qsTr("El")
                                color: Styles.color.textDark
                                font { family: Styles.font.family; pixelSize: Styles.fontSize.subItem; bold: true }
                                verticalAlignment: Text.AlignVCenter
                            }
                            AppText {
                                width: parent.width * 0.40; height: parent.height
                                text: qsTr("Factor")
                                color: Styles.color.textDark
                                font { family: Styles.font.family; pixelSize: Styles.fontSize.subItem; bold: true }
                                verticalAlignment: Text.AlignVCenter
                            }
                            AppText {
                                width: parent.width * 0.35; height: parent.height
                                text: qsTr("Offset (%)")
                                color: Styles.color.textDark
                                font { family: Styles.font.family; pixelSize: Styles.fontSize.subItem; bold: true }
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }

                    // --- Scrollable body ---
                    Rectangle {
                        width: tableWrapper.width
                        height: tableWrapper.height - headerRow.height
                        color: "transparent"

                        ListView {
                            id: tableView
                            anchors.fill: parent
                            clip: true
                            model: userFactor.tableData
                            spacing: 0

                            delegate: Rectangle {
                                id: factorRow
                                required property var modelData
                                required property int index

                                width: tableView.width
                                height: Styles.theme.scaleHeight(34)
                                color: index % 2 === 0
                                       ? Styles.theme.cardBackground
                                       : Qt.rgba(0, 0, 0, 0.03)

                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width; height: 1
                                    color: Styles.color.tableRowSeparator
                                }

                                Row {
                                    anchors.fill: parent
                                    anchors.leftMargin: Styles.theme.scaleWidth(8)
                                    anchors.rightMargin: Styles.theme.scaleWidth(8)

                                    // El — read-only
                                    AppText {
                                        width: parent.width * 0.25; height: parent.height
                                        text: factorRow.modelData.element
                                        color: Styles.color.textDark
                                        font { family: Styles.font.family; pixelSize: Styles.fontSize.subItem }
                                        verticalAlignment: Text.AlignVCenter
                                    }

                                    // Factor — editable
                                    Rectangle {
                                        width: parent.width * 0.40; height: parent.height
                                        color: factorEdit.activeFocus
                                               ? Qt.rgba(0.05, 0.45, 0.85, 0.08) : "transparent"
                                        border.color: factorEdit.activeFocus ? Styles.color.darkCerulean : "transparent"
                                        border.width: 1; radius: 3

                                        TextInput {
                                            id: factorEdit
                                            anchors.fill: parent; anchors.margins: 4
                                            text: factorRow.modelData.factor.toFixed(3)
                                            color: Styles.color.textDark
                                            font { family: Styles.font.family; pixelSize: Styles.fontSize.subItem }
                                            verticalAlignment: Text.AlignVCenter
                                            inputMethodHints: Qt.ImhFormattedNumbersOnly
                                            selectByMouse: true

                                            onEditingFinished: {
                                                let v = parseFloat(text)
                                                // The field shows 3 decimals; leaving it untouched must not round the factor.
                                                if (text === factorRow.modelData.factor.toFixed(3))
                                                    return
                                                if (!isNaN(v)) {
                                                    let d = userFactor.tableData
                                                    d[factorRow.index] = { element: factorRow.modelData.element, factor: v, offset: d[factorRow.index].offset }
                                                    tableData = d
                                                } else {
                                                    text = modelData.factor.toFixed(3)
                                                }
                                            }
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            visible: !factorEdit.activeFocus
                                            cursorShape: Qt.IBeamCursor
                                            onClicked: factorEdit.forceActiveFocus()
                                        }
                                    }

                                    // Offset (%) — editable
                                    Rectangle {
                                        width: parent.width * 0.35; height: parent.height
                                        color: offsetEdit.activeFocus
                                               ? Qt.rgba(0.05, 0.45, 0.85, 0.08) : "transparent"
                                        border.color: offsetEdit.activeFocus ? Styles.color.darkCerulean : "transparent"
                                        border.width: 1; radius: 3

                                        TextInput {
                                            id: offsetEdit
                                            anchors.fill: parent; anchors.margins: 4
                                            text: factorRow.modelData.offset.toFixed(3)
                                            color: Styles.color.textDark
                                            font { family: Styles.font.family; pixelSize: Styles.fontSize.subItem }
                                            verticalAlignment: Text.AlignVCenter
                                            inputMethodHints: Qt.ImhFormattedNumbersOnly
                                            selectByMouse: true

                                            onEditingFinished: {
                                                let v = parseFloat(text)
                                                if (text === factorRow.modelData.offset.toFixed(3))
                                                    return
                                                if (!isNaN(v)) {
                                                    let d = userFactor.tableData
                                                    d[factorRow.index] = { element: factorRow.modelData.element, factor: d[factorRow.index].factor, offset: v }
                                                    tableData = d
                                                } else {
                                                    text = modelData.offset.toFixed(3)
                                                }
                                            }
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            visible: !offsetEdit.activeFocus
                                            cursorShape: Qt.IBeamCursor
                                            onClicked: offsetEdit.forceActiveFocus()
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

    /** @brief Sends the edited factors and/or the newly picked active template to the middleware. */
    function doSave() {
        let name = selectedName()
        if (name === "")
            return
        if (tableEdited())
            AppInterface.analysis.updateUserFactorTemplate(name, tableData)
        if (activeChanged()) {
            AppInterface.analysis.setActiveUserFactor(name)
            AppInterface.settings.activeUserFactor = name
        }
    }
}
