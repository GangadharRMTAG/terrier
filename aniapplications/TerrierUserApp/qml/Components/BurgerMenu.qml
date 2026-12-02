/**
 * @file      qml/Components/BurgerMenu.qml
 * @brief     Inspection settings menu with collapsible sections and permission-based row states.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import Terrier

Item {
    id: root
    objectName: "BurgerMenu"
    /** @brief Title shown in the header; an empty string hides the header. */
    property string menuTitle: "Inspection Settings"
    /** @brief Menu content: "navigation" (inspection settings) or "settings" (device settings). */
    property string menuType: "navigation"
    /** @c true when a header title is shown. */
    property bool showTitle: menuTitle.length > 0
    /** @brief Data passed in by PageManager when the menu is opened as a page. */
    property var pageData: []

    /** @brief Emitted when the menu is closed with the back or close button (settings menu). */
    signal closed()
    /**
     * @brief Emitted when a child row without an action is clicked.
     * @param sectionTitle Title of the row's section.
     * @param itemTitle Title of the clicked row.
     */
    signal itemClicked(string sectionTitle, string itemTitle)

    ListModel {
        id: navigationModel

        // Testing
        ListElement { rowType: "section"; sectionIndex: 0; sectionTitle: "Testing"; title: "Testing"; icon: ""; expanded: false; visibleRow: true; actionID: "TEST"; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 0; sectionTitle: "Testing"; title: "Methods Display"; icon: ""; visibleRow: true; actionID: "MDSP"; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 0; sectionTitle: "Testing"; title: "Multiple Test"; icon: ""; visibleRow: true; actionID: "MUTT"; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 0; sectionTitle: "Testing"; title: "Test Times"; icon: ""; visibleRow: true; actionID: "BEAM"; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 0; sectionTitle: "Testing"; title: "Notes"; icon: ""; visibleRow: true; actionID: "TSTF"; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 0; sectionTitle: "Testing"; title: "Export Settings"; icon: ""; visibleRow: true; actionID: "EXPO"; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 0; sectionTitle: "Testing"; title: "User Factor"; icon: ""; visibleRow: true; actionID: "USEF"; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 0; sectionTitle: "Testing"; title: "Grade Match"; icon: ""; visibleRow: true; actionID: "GMCH"; disabledRow: false }

        // Method
        ListElement { rowType: "section"; sectionIndex: 1; sectionTitle: "Method"; title: "Method"; icon: ""; expanded: false; visibleRow: true; actionID: ""; disabledRow: false }

        // Results
        ListElement { rowType: "section"; sectionIndex: 2; sectionTitle: "Results"; title: "Results"; icon: ""; expanded: false; visibleRow: true; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 2; sectionTitle: "Results"; title: "Recent Results"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 2; sectionTitle: "Results"; title: "Export Results"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 2; sectionTitle: "Results"; title: "Delete Results"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }

        // Elements
        ListElement { rowType: "section"; sectionIndex: 3; sectionTitle: "Elements"; title: "Elements"; icon: "#"; expanded: false; visibleRow: true; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 3; sectionTitle: "Elements"; title: "Element List"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 3; sectionTitle: "Elements"; title: "Element Limits"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 3; sectionTitle: "Elements"; title: "Element order"; icon: ""; visibleRow: false; actionID: "ELOR"; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 3; sectionTitle: "Elements"; title: "Element Suite"; icon: ""; visibleRow: false; actionID: "ELSU"; disabledRow: false }

        // Display
        ListElement { rowType: "section"; sectionIndex: 4; sectionTitle: "Display"; title: "Display"; icon: ""; expanded: false; visibleRow: true; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 4; sectionTitle: "Display"; title: "Brightness"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 4; sectionTitle: "Display"; title: "Theme"; icon: ""; visibleRow: false; actionID: "DSPL"; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 4; sectionTitle: "Display"; title: "Language"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }

        // Reports
        ListElement { rowType: "section"; sectionIndex: 5; sectionTitle: "Reports"; title: "Reports"; icon: ""; expanded: false; visibleRow: true; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 5; sectionTitle: "Reports"; title: "PDF Report"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 5; sectionTitle: "Reports"; title: "CSV Export"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
    }

    ListModel {
        id: settingsModel

        // Advance Settings
        ListElement { rowType: "section"; sectionIndex: 0; sectionTitle: "Advance Settings"; title: "Advance Settings"; icon: ""; expanded: true; visibleRow: true; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 0; sectionTitle: "Advance Settings"; title: "Calibrations"; icon: ""; visibleRow: true; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 0; sectionTitle: "Advance Settings"; title: "Instrument Settings"; icon: ""; visibleRow: true; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 0; sectionTitle: "Advance Settings"; title: "Software Version"; icon: ""; visibleRow: true; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 0; sectionTitle: "Advance Settings"; title: "Date & Time"; icon: ""; visibleRow: true; actionID: ""; disabledRow: false }

        // Device Status
        ListElement { rowType: "section"; sectionIndex: 1; sectionTitle: "Device Status"; title: "Device Status"; icon: ""; expanded: false; visibleRow: true; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 1; sectionTitle: "Device Status"; title: "Battery Status"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 1; sectionTitle: "Device Status"; title: "Temperature"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 1; sectionTitle: "Device Status"; title: "Detector Status"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }

        // Connectivity
        ListElement { rowType: "section"; sectionIndex: 2; sectionTitle: "Connectivity"; title: "Connectivity"; icon: ""; expanded: false; visibleRow: true; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 2; sectionTitle: "Connectivity"; title: "Wi-Fi"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 2; sectionTitle: "Connectivity"; title: "Bluetooth"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 2; sectionTitle: "Connectivity"; title: "USB"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
        ListElement { rowType: "child"; sectionIndex: 2; sectionTitle: "Connectivity"; title: "LOGOUT"; icon: ""; visibleRow: false; actionID: ""; disabledRow: false }
    }

    /** @brief Row model currently shown (navigationModel or settingsModel, depending on menuType). */
    property var currentModel: menuType === "settings" ? settingsModel : navigationModel

    /**
     * @brief Expands or collapses a section and shows/hides its permitted children.
     * @param sectionIndex Index of the section to toggle.
     */
    function toggleSection(sectionIndex)
    {
        let model = root.currentModel
        for (var i = 0; i < model.count; ++i)
            if (model.get(i).rowType === "section" && model.get(i).sectionIndex === sectionIndex)
                break
        if (i === model.count)
            return
        let newExpanded = !model.get(i).expanded
        model.setProperty(i, "expanded", newExpanded)
        for (let j = i + 1; j < model.count; ++j) {
            let child = model.get(j)
            if (child.rowType !== "child" || child.sectionIndex !== sectionIndex)
                break
            model.setProperty(j, "visibleRow", newExpanded && isPermitted(child))
        }
    }

    /** @brief Rebuilds the "Method" section rows from the available method names. */
    function updateMethodList() {
        var methodNames = AppInterface.methodListVm.methodNames, sectionRow = -1
        for (let i = navigationModel.count - 1; i >= 0; --i) {
            let item = navigationModel.get(i)
            if (item.rowType === "section" && item.sectionIndex === 1)
                sectionRow = i
            if (item.rowType === "child" && item.sectionIndex === 1)
                navigationModel.remove(i)
        }
        if (sectionRow < 0)
            return
        let expanded = navigationModel.get(sectionRow).expanded
        for (let j = 0; j < methodNames.length; ++j){
            navigationModel.insert(sectionRow + 1 + j,
                                   { rowType: "child",
                                       sectionIndex: 1,
                                       sectionTitle: "Method",
                                       title: methodNames[j],
                                       icon: "",
                                       visibleRow: expanded,
                                       actionID: "",
                                       disabledRow: false
                                   })
        }
    }

    /**
     * @brief Checks whether the logged-in user may see a row.
     * @param row Model row.
     * @return @c true if the row has no action or the action is permitted.
     */
    function isPermitted(row) {
        return row.actionID === "" || AppInterface.analysis.hasActionPermission(row.actionID)
    }

    /**
     * @brief Checks whether a row's action is present but disabled (rendered grey).
     * @param row Model row.
     * @return @c true if the action is disabled.
     */
    function isRowDisabled(row) {
        return row.actionID ? AppInterface.analysis.isActionDisabled(row.actionID) : false
    }


    /**
     * @brief Collects the permitted child rows of a section for the Testing menu page.
     * @param sectionIndex Section index.
     * @return Array of {title, icon, actionID, sectionTitle, disabledRow} objects.
     */
    function getSectionItems(sectionIndex) {
        let items = []

        for (let i = 0; i < root.currentModel.count; ++i) {
            let row = root.currentModel.get(i)

            if (row.rowType === "child"
                    && row.sectionIndex === sectionIndex
                    && root.isPermitted(row)) {

                items.push({
                    title: row.title,
                    icon: row.icon,
                    actionID: row.actionID,
                    sectionTitle: row.sectionTitle,
                    disabledRow: root.isRowDisabled(row)
                })
            }
        }

        return items
    }

    /**
     * @brief Checks whether any child of a section is permitted.
     * @param model Row model.
     * @param si Section index.
     * @return @c true if at least one child is permitted.
     */
    function sectionHasPermittedChild(model, si) {
        for (let k = 0; k < model.count; ++k) {
            let c = model.get(k)
            if (c.rowType === "child" && c.sectionIndex === si && isPermitted(c)){
                return true
            }
        }
        return false
    }

    /**
     * @brief Returns the expanded flag of a section header.
     * @param model Row model.
     * @param si Section index.
     * @return Expanded state, or @c false if the section is not found.
     */
    function sectionExpanded(model, si) {
        for (let k = 0; k < model.count; ++k) {
            let r = model.get(k)
            if (r.rowType === "section" && r.sectionIndex === si){
                return r.expanded
            }
        }
        return false
    }

    // Recompute which rows are shown (permission + section expansion).

    /**
     * @brief Recomputes which rows are shown from permissions and section expansion.
     * @param model Row model to update.
     */
    function setVisibleAfterPermissions(model)
    {
        for (let i = 0; i < model.count; ++i) {
            let row = model.get(i)
            model.setProperty(i, "visibleRow",
                              row.rowType === "section"
                              ? sectionHasPermittedChild(model, row.sectionIndex)
                              : isPermitted(row) && sectionHasPermittedChild(model, row.sectionIndex) && sectionExpanded(model, row.sectionIndex))
        }
    }

    /**
     * @brief Stores the disabled state of every row so delegates render it grey.
     * @param model Row model to update.
     */
    function setDisabledAfterPermissions(model)
    {
        for (let i = 0; i < model.count; ++i)
            model.setProperty(i, "disabledRow", isRowDisabled(model.get(i)))
    }

    /** @brief Re-applies the logged-in user's permissions to the current menu. */
    function applyUserPermissions()
    {
        setVisibleAfterPermissions(root.currentModel)
        setDisabledAfterPermissions(root.currentModel)
    }

    Connections {
        target: AppInterface.analysis

        function onUserTypeChanged() { root.applyUserPermissions() }
        function onActionsDataChanged() { root.applyUserPermissions() }
        function onIsLoggedInChanged() { root.applyUserPermissions() }
    }

    Connections {
        target: AppInterface.methodListVm

        function onMethodListChanged() {
            root.updateMethodList()
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Styles.theme.burgerMenuBackgrond
    }

    Column {
        anchors.fill: parent

        Header {
            width: parent.width
            height: root.showTitle ? 44 : 0
            visible: root.showTitle
            title: root.menuTitle
            backgroundColor: Styles.theme.burgerMenuBackgrond
            textColor: Styles.color.textDark
            onBackClicked: {
                if (root.menuType === "navigation") {
                    mainApp.navMenuOpen = true
                    mainApp.pageManager.popAction()
                } else {
                    root.closed()
                }
            }
            onCloseClicked: {
                if (root.menuType === "navigation") {
                    mainApp.navMenuOpen = true
                    mainApp.pageManager.popAction()
                } else {
                    root.closed()
                }
            }
        }


        ListView {
            id: menuList
            width: parent.width
            height: parent.height - (root.showTitle ? 48 : 0)
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: root.currentModel
            delegate: FlatButton {
                id: menuRow

                required property var model
                required property int index

                width: menuList.width
                height: model.visibleRow ? Styles.theme.scaleHeight(44) : 0
                visible: model.visibleRow
                // disabledRow is stored in the model by applyUserPermissions and
                // updated via setProperty, so the grey state re-renders reliably
                enabled: model.rowType === "section" || !model.disabledRow
                disabled: model.rowType === "child" && model.disabledRow
                isSection: model.rowType === "section"
                label: model.title
                labelImg: model.icon
                showIcon:model.icon !== ""
                labelControl.font.pixelSize:  Styles.fontSize.small

                isSelected:model.rowType === "section" && model.expanded

                isArrow:model.rowType === "section"
                iconName:model.rowType === "section"? (model.expanded ? Styles.icons.uparrow: Styles.icons.rightArrow): ""

                isLast: index === menuList.count - 1

                onClicked: {
                    // Hard block: a disabled row must never do anything.
                    if (model.rowType === "child" && root.isRowDisabled(model)) {
                        console.log("Blocked click on disabled row:", model.title)
                        return
                    }


                    if (model.rowType === "section") {
                        let sectionItems = root.getSectionItems(model.sectionIndex)
                        mainApp.pageManager.pushAction("TEST", {sectionTitle: model.sectionTitle,menuItems: sectionItems})
                        root.toggleSection(model.sectionIndex)
                        return
                    }

                    if (model.rowType === "child") {
                        if (model.sectionTitle === "Method")
                            AppInterface.methodListVm.setCurrentMethod(model.title)
                        if (model.title === "LOGOUT" || model.actionID === "LOGT") {
                            console.log("logout")
                            AppInterface.analysis.logout()
                            mainWindow.pageManager.setAction("LOGN")
                            return
                        }
                        if (model.actionID !== "") {
                            mainApp.pageManager.pushAction(model.actionID)
                            return
                        }

                        if(model.actionID === "" && model.sectionTitle !== "Method" && model.rowType !== "section"){
                            return
                        }
                        root.itemClicked(model.sectionTitle, model.title)
                    }
                }
            }
        }
    }

    Component.onCompleted: {
        updateMethodList()
        applyUserPermissions()
    }
}
