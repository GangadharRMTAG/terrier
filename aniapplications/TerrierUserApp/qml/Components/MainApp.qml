/**
 * @file      qml/Components/MainApp.qml
 * @brief     Main content area hosting the PageManager, action bar, and overlay menus.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import Terrier

Item {
    id: mainApp
    objectName: "MainApp"

    /** @brief Page stack manager that loads the current page. */
    property alias pageManager: _pageManager
    /** @brief Placeholder UI data (favorites) until the middleware provides it. */
    property UiDummyData demoData: null
    /** @brief Action definitions (page URLs, names, icons) by action ID. */
    property alias actionsData: _actionsData

    /** @brief Whether the main navigation menu overlay is open. */
    property bool navMenuOpen: false
    /** @brief Whether the settings menu overlay is open. */
    property bool settingsMenuOpen: false
    /** @brief Whether the favorites panel overlay is open. */
    property bool favoritesOpen: false
    /** @c true while the Results page ("RSHY") is shown; overlays are only available there. */
    readonly property bool isOnHomePage: _pageManager.currentPageName === "RSHY"
    /** @brief Height of the fixed area above the pages (the action bar). */
    property real topFixedAreaHeight: actionBar.height

    ActionData {
        id: _actionsData
    }

    ActionBar {
        id: actionBar
        width: parent.width
        height: Styles.theme.scaleHeight(56)
        visible: false//mainApp.isOnHomePage
        settingsActive: mainApp.settingsMenuOpen
        favoritesActive: mainApp.favoritesOpen
        onSettingsClicked: {
            mainApp.navMenuOpen = false
            mainApp.favoritesOpen = false
            mainApp.settingsMenuOpen = !mainApp.settingsMenuOpen
        }
        onStarClicked: {
            mainApp.navMenuOpen = false
            mainApp.settingsMenuOpen = false
            mainApp.favoritesOpen = !mainApp.favoritesOpen
        }
    }

    PageManager {
        id: _pageManager
        anchors {
            top: (mainApp.isOnHomePage && actionBar.visible) ? actionBar.bottom : parent.top
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        actionsData: _actionsData

        Component.onCompleted: setAction("LOGN")
    }

    BurgerMenu {
        anchors {
            top: actionBar.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        visible: mainApp.isOnHomePage && mainApp.settingsMenuOpen
        z: 20
        menuTitle: qsTr("Settings")
        menuType: "settings"
        onClosed: mainApp.settingsMenuOpen = false
        onItemClicked: mainApp.settingsMenuOpen = false
    }

    FavoritesPanel {
        anchors {
            top: actionBar.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        visible: mainApp.isOnHomePage && mainApp.favoritesOpen
        z: 20
        favoritesTitle: mainApp.demoData ? mainApp.demoData.favoritesTitle : ""
        favoritesData: mainApp.demoData ? mainApp.demoData.favoritesData : []
        onClosed: mainApp.favoritesOpen = false
        onCardClicked: mainApp.favoritesOpen = false
    }

    MainMenuPage {
        id: mainMenuPage

        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        visible: mainApp.isOnHomePage && mainApp.navMenuOpen
        z: 20
    }
}
