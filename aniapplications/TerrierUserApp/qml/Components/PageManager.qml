/**
 * @file      qml/Components/PageManager.qml
 * @brief     Loads pages from action IDs and maintains the navigation back stack.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.Controls
import Terrier

FocusScope {
    id: pageManager

    /** @brief Action definitions used to resolve action IDs to page URLs (ActionData). */
    property var actionsData
    /** @brief Data passed to the most recently loaded page (deep-copied into page.pageData). */
    property var pageData
    /** @brief Stack of action IDs; the last entry is the current page. */
    property var pageStack: []

    /** @brief URL of the loaded page. */
    property alias source: loader.source
    /** @brief The loaded page item, or null. */
    readonly property Item currentPage: loader.item as Item
    /** @brief Action ID of the current page, or an empty string. */
    readonly property string currentPageName: pageStack.length ? pageStack[pageStack.length - 1] : ""
    /** @brief Title of the loaded page if it is a Page, or an empty string. */
    readonly property string pageTitle: (loader.status === Loader.Ready && loader.item instanceof Page)
                                        ? (loader.item as Page).title : ""

    /** @brief Emitted before the current page is popped off the stack. */
    signal popActionInvoked()
    /**
     * @brief Emitted after an action was forwarded to the current page.
     * @param actionID Forwarded action ID.
     */
    signal taskInvokedOnPage(var actionID)

    onCurrentPageNameChanged: console.info("Page changed to", currentPageName)

    Loader {
        id: loader
        clip: true
        anchors.fill: parent
        onLoaded: {
            if (pageManager.pageData !== undefined && item)
                item.pageData = JSON.parse(JSON.stringify(pageManager.pageData))
            if (item)
                item.forceActiveFocus()
        }
    }

    /**
     * @brief Loads the page registered for an action and runs its optional action callback.
     * @param actionID Action identifier.
     * @param data Page data; when undefined the previous pageData is kept.
     */
    function runAction(actionID, data) {
        let page = actionsData.getValue(actionID, "page")
        if (page === undefined) {
            console.warn("Cannot open action", actionID, "- no page is registered for it")
            return
        }

        saveCurrentPage()

        // Update pageData only when new data is provided
        if (data !== undefined)
            pageManager.pageData = data

        pageManager.source = page

        let action = actionsData.getValue(actionID, "action")
        if (typeof action === "function")
            action()
    }

    /**
     * @brief Pushes a page onto the stack and loads it.
     * @param actionID Action identifier.
     * @param data Optional page data.
     */
    function pushAction(actionID, data) {
        let tmpStack = pageStack
        tmpStack.push(actionID)
        pageStack = tmpStack
        runAction(actionID, data)
    }

    /** @brief Saves the current page if it is a settings page, so leaving it never loses edits. */
    function saveCurrentPage() {
        const page = loader.item as SettingsPage
        if (page)
            page.saveChanges()
    }

    /** @brief Returns to the previous page (the root page is never popped). */
    function popAction() {
        if (pageStack.length <= 1)
            return

        popActionInvoked()
        saveCurrentPage()
        let tmpStack = pageStack
        tmpStack.pop()
        pageStack = tmpStack
        loader.source = ""
        runAction(pageStack[pageStack.length - 1], pageData)
    }

    /**
     * @brief Replaces the whole stack with a single page.
     * @param actionID Action identifier.
     * @param data Optional page data.
     */
    function setAction(actionID, data) {
        pageStack = [actionID]
        runAction(actionID, data)
    }

    /**
     * @brief Replaces the current page without changing the stack depth.
     * @param actionID Action identifier.
     * @param data Page data (defaults to an empty array).
     */
    function replaceAction(actionID, data = []) {
        if (!pageStack.length)
            return

        let tmpStack = pageStack
        tmpStack[tmpStack.length - 1] = actionID
        pageStack = tmpStack
        runAction(actionID, data)
    }

    /**
     * @brief Truncates the stack to @p index entries and pushes a page.
     * @param actionID Action identifier.
     * @param data Optional page data.
     * @param index New stack depth before the push.
     */
    function appendActionToPosn(actionID, data, index) {
        let tmpStack = pageStack
        tmpStack.length = index
        tmpStack.push(actionID)
        pageStack = tmpStack
        runAction(actionID, data)
    }

    /**
     * @brief Forwards an action to the current page.
     * @details Emits taskInvokedOnPage(); a page that handles actions connects to it
     * through AppShell.pageManager.
     * @param actionID Action identifier.
     */
    function invokeActionOnPage(actionID) {
        if (!currentPage)
            return
        taskInvokedOnPage(actionID)
    }

    /**
     * @brief Returns the action ID of the current page.
     * @return Current action ID, or an empty string.
     */
    function getActionID() {
        return pageStack.length ? pageStack[pageStack.length - 1] : ""
    }
}
