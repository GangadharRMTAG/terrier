/**
 * @file      qml/Main.qml
 * @brief     Main application window hosting the StatusBar and MainApp (PageManager host).
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.Window
import QtQuick.Controls.Fusion
import Terrier

Window {
    id: mainWindow

    width: Styles.appWidth
    height: Styles.appHeight
    minimumWidth: Styles.appWidth
    minimumHeight: Styles.appHeight
    visible: true
    title: qsTr("Terrier")
    color: Styles.theme.pageBackground

    Component.onCompleted: {
        Styles.theme.liveWindowWidth = mainWindow.width
        Styles.theme.liveWindowHeight = mainWindow.height

        // Embedded device auto-connects to its fixed middleware IP.
        if (AppInterface.isIMXBuild)
            AppInterface.connectToMiddleware("127.0.0.1")
    }
    onWidthChanged: Styles.theme.liveWindowWidth = mainWindow.width
    onHeightChanged: Styles.theme.liveWindowHeight = mainWindow.height

    /** @brief Page stack manager that loads the current page. */
    property alias pageManager: mainApp.pageManager
    /** @brief Action definitions (page URLs, names, icons) by action ID. */
    property alias actionsData: mainApp.actionsData
    /** @brief Shows the blocking busy overlay while @c true. */
    property alias isBusyIndicator: busyIndicator.running
    /** @brief Text field that currently has keyboard focus (used by the virtual keyboard). */
    property Item currentTextField: null
    /** @brief Y position of MainApp before it was shifted for the virtual keyboard. */
    property real originalMainAppY: 0
    /** @brief The main content area (pages, action bar and overlay menus). */
    property alias mainApp: mainApp
    /** @brief Height of the fixed area above the pages. */
    property alias actionBarHeight: mainApp.topFixedAreaHeight

    /**
     * @brief Shifts the main content up so a focused field stays visible above the virtual keyboard.
     * @param offset Distance to scroll; 0 restores the original position.
     */
    function scroll(offset)
    {
        if(offset === 0)
        {
            mainApp.y = statusBar.height
        }
        else
        {
            mainApp.y = statusBar.height - offset - actionBarHeight
        }
    }

    UiDummyData {
        id: uiData
    }

    Item {
        anchors.fill: parent

        StatusBar {
            id: statusBar
            width: parent.width
            height: Styles.theme.scaleHeight(32)
            anchors.top: parent.top

            onBurgerClicked: {
                console.log("StatusBar hamburger clicked")

                mainApp.settingsMenuOpen = false
                mainApp.favoritesOpen = false
                mainApp.navMenuOpen = !mainApp.navMenuOpen

                console.log("Navigation menu open:", mainApp.navMenuOpen)
            }
        }

        MainApp {
            id: mainApp
            width: parent.width
            height: parent.height - statusBar.height
            y: statusBar.height
        }
    }
    Loader {
        id: _keyBoard
        objectName: "MainWindow.VirtualKeyboard"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        focus: true
        source: AppInterface.isIMXBuild ? Qt.resolvedUrl("Components/KeyboardLoader.qml") : ""
    }

    Rectangle {
        id: busyRect
        objectName: "BusyRectangle"
        anchors.fill: parent
        visible: busyIndicator.running
        color: "#8EB1C7"
        opacity: visible ? 0.5 : 0
        z: 8
        MouseArea {
            anchors.fill: busyRect
            enabled: busyIndicator.running //busyRect.visible
            propagateComposedEvents: false
            preventStealing: busyRect.visible
        }
        BusyIndicator {
            id: busyIndicator
            width: busyRect.width / 4
            height: busyRect.height / 4
            anchors.centerIn: parent
            running: false
            z: 10
        }
        Behavior on opacity {
            OpacityAnimator {
                duration: 125
                easing.type: Easing.InOutQuad
            }
        }
    }

    ConnectionDialog {
        id: connectionDialog
        anchors.fill: parent
        visible: !AppInterface.isIMXBuild
    }
}
