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

    /** @brief Settings as currently edited on the page, in the layout that is sent to the middleware. */
    property var currentPageData

    /** @brief Deep copy of pageData taken when the page loaded; initialises the controls. */
    property var _pageDataOriginal: ({})
    /**
     * @brief editedData() as JSON right after loading or saving; empty until settings were received.
     * @details Compared with the page's own values rather than with pageData, because the
     * middleware sends some settings in a different layout than the one it accepts.
     */
    property string _savedState: ""
    /** @c true once the page and its controls exist, so settings can be loaded into them. */
    property bool _completed: false
    /** @brief Method id at load time; saving is refused if the method changed meanwhile. */
    property var _methodIdOriginal
    /** @brief Method family at load time (e.g. "alloyplus", "rohs", "soil"). */
    property var _methodFamily

    /** @brief Emitted after the original settings have been captured. */
    signal dataLoaded()

    /**
     * @brief Loads the controls from pageData and takes the result as the unchanged state.
     * @details Without received settings the page stays "not loaded" and is never saved.
     */
    function loadOriginal() {
        settingsPage._savedState = ""
        settingsPage._methodIdOriginal = AppInterface.methodListVm.methodId
        settingsPage._methodFamily = AppInterface.methodListVm.methodFamily
        settingsPage._pageDataOriginal = JSON.parse(JSON.stringify(settingsPage.pageData || {}))
        dataLoaded()
        if (hasReceivedData())
            markUnchanged()
    }

    /**
     * @brief Checks whether pageData holds any settings.
     * @return @c true if settings were received.
     */
    function hasReceivedData() {
        return !!(settingsPage.pageData && Object.keys(settingsPage.pageData).length)
    }

    /**
     * @brief Returns the values to compare for changes; override if currentPageData is not enough.
     * @return Any JSON-serialisable value.
     */
    function editedData() {
        return settingsPage.currentPageData
    }

    /** @brief Takes the current values as the unchanged state. */
    function markUnchanged() {
        settingsPage._savedState = JSON.stringify(editedData()) || ""
    }

    Component.onCompleted: {
        _completed = true
        loadOriginal()
    }

    onPageDataChanged: {
        // Keep the user's edits when newer settings arrive while the page is open.
        if (!_completed || (hasReceivedData() && dirty()))
            return
        loadOriginal()
    }

    /**
     * @brief Checks whether the user changed anything since loading or the last save.
     * @return @c true if there are unsaved changes; always @c false before settings were received.
     */
    function dirty() {
        return settingsPage._savedState !== "" && JSON.stringify(editedData()) !== settingsPage._savedState
    }

    /**
     * @brief Takes over the text of the field being edited.
     * @details Fields store their text when they lose focus, which tapping the back arrow does
     * not cause. Text still being composed on the virtual keyboard is committed as well.
     */
    function finishEditing() {
        Qt.inputMethod.commit()
        const item = settingsPage.Window.activeFocusItem
        if (item && item.editingFinished !== undefined)
            item.focus = false
    }

    /**
     * @brief Saves the edited settings via doSave() if they changed and the method is unchanged.
     * @details PageManager calls it whenever the page is left; calling it again writes nothing.
     */
    function saveChanges() {
        finishEditing()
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
        markUnchanged()
    }

    /** @brief Writes the edited settings to the middleware; must be overridden by each settings page. */
    function doSave() {
        console.warn("Settings not saved:", settingsPage.objectName || "this settings page", "does not implement doSave()")
    }
}
