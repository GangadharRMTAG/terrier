/**
 * @file      qml/Pages/SettingsPage.qml
 * @brief     Base page providing the load/save lifecycle for settings screens.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.Controls
import Terrier

Page {
    id: settingsPage

    background: Rectangle { color: Styles.theme.pageBackground }

    /** @brief Settings as received from the middleware (bound by each settings page). */
    property var pageData

    /** @brief Settings as currently edited on the page; saved when it differs from the original. */
    property var currentPageData

    /** @brief Deep copy of pageData taken when the page loaded (baseline for change detection). */
    property var _pageDataOriginal
    /** @brief Method id at load time; saving is refused if the method changed meanwhile. */
    property var _methodIdOriginal
    /** @brief Method family at load time (e.g. "alloyplus", "rohs", "soil"). */
    property var _methodFamily

    /** @brief Emitted after the original settings have been captured. */
    signal dataLoaded()

    /** @brief Captures the method and a deep copy of pageData as the unchanged baseline. */
    function loadOriginal() {
        settingsPage._methodIdOriginal = AppInterface.methodListVm.methodId
        settingsPage._methodFamily = AppInterface.methodListVm.methodFamily
        settingsPage._pageDataOriginal = JSON.parse(JSON.stringify(settingsPage.pageData || {}))
        dataLoaded()
    }

    Component.onCompleted: loadOriginal()

    onPageDataChanged: {
        let hasData = !!(pageData && Object.keys(pageData).length)
        let origHas = !!( _pageDataOriginal && Object.keys(_pageDataOriginal).length)
        if (hasData && origHas)
            return
        loadOriginal()
    }

    /**
     * @brief Checks whether the edited settings differ from the original.
     * @return @c true if currentPageData differs from _pageDataOriginal.
     */
    function dirty() {
        let origObj = settingsPage._pageDataOriginal
        let newObj = settingsPage.currentPageData
        return JSON.stringify(origObj) !== JSON.stringify(newObj)
    }

    /** @brief Saves the edited settings via doSave() if they changed and the method is unchanged. */
    function saveChanges() {
        if (AppInterface.methodListVm.methodId.length === 0) {
            console.error("Settings not saved: no analysis method is selected")
            return
        }
        if (AppInterface.methodListVm.methodId !== settingsPage._methodIdOriginal) {
            console.error("Settings not saved: the method changed from", settingsPage._methodIdOriginal, "to", AppInterface.methodListVm.methodId, "while editing")
            return
        }
        if (!dirty()) {
            console.debug("Settings not saved: nothing changed")
            return
        }
        doSave()
    }

    /** @brief Writes the edited settings to the middleware; must be overridden by each settings page. */
    function doSave() {
        console.warn("Settings not saved:", settingsPage.objectName || "this settings page", "does not implement doSave()")
    }
}
