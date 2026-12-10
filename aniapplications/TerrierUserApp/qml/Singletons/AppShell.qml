/**
 * @file      qml/Singletons/AppShell.qml
 * @brief     Singleton giving components typed access to the main window, content area and page manager.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma Singleton
import QtQuick
import Terrier

QtObject {
    /**
     * @brief The application window; set once by Main.qml when it is created.
     * @details Null until then, so only use it from handlers, or guard bindings against null.
     */
    property Main window: null

    /** @brief The main content area (pages, action bar and overlay menus), or null. */
    readonly property MainApp mainApp: window ? window.mainApp : null

    /** @brief The page stack manager, or null. */
    readonly property PageManager pageManager: mainApp ? mainApp.pageManager : null
}
