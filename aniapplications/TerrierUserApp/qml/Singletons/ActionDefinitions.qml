/**
 * @file      qml/Singletons/ActionDefinitions.qml
 * @brief     Singleton mapping action IDs to display names, icons, and page URLs.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma Singleton
import QtQuick
import Terrier

QtObject {
    /** @brief Action definitions by action ID: {name, ligature (icon), page (URL)}. */
    property var actions: ({
        "MDSP": { name: qsTr("METHODS DISPLAY"), ligature: Styles.icons.target, page: Qt.resolvedUrl("../Pages/MethodDisplay.qml") },
        "MUTT": { name: qsTr("MULTIPLE TEST"), ligature: Styles.icons.play, page: Qt.resolvedUrl("../Pages/MultipleTests.qml") },
        "BEAM": { name: qsTr("TEST TIMES"), ligature: Styles.icons.spectrum, page: Qt.resolvedUrl("../Pages/BeamConfiguration.qml") },
        "TSTF": { name: qsTr("NOTES"), ligature: Styles.icons.notes, page: Qt.resolvedUrl("../Pages/NotesSettingsPage.qml") },
        "RSHY": { name: qsTr("RESULTS"), ligature: Styles.icons.chartline, page: Qt.resolvedUrl("../Pages/RecentHistoryPage.qml") },
        "LOGN": { name: qsTr("LOGIN"),                                     page:Qt.resolvedUrl("../Pages/LoginPage.qml")},
        "EXPO": { name: qsTr("EXPORT SETTINGS"),                          page:Qt.resolvedUrl("../Pages/ExportSettingPage.qml")},
        "DSPL": { name: qsTr("THEME"),                                    page: Qt.resolvedUrl("../Pages/ThemePage.qml") },
        "USEF": { name: qsTr("USER FACTOR"),                              page: Qt.resolvedUrl("../Pages/UserFactorPage.qml") },
        "ELOR": { name: qsTr("ELEMENT ORDER"),                            page:Qt.resolvedUrl("../Pages/ElementOrderPage.qml")},
        "ELSU": { name: qsTr("ELEMENT SUITE"),                            page:Qt.resolvedUrl("../Pages/ElementSuite.qml")},
        "GMCH": { name: qsTr("GRADE MATCH"),                              page:Qt.resolvedUrl("../Pages/GradeMatchPage.qml")},
        "TEST": { name: qsTr("TESTING"),                                  page: Qt.resolvedUrl("../Pages/TestingMenuPage.qml") },
        "MAME": { name: qsTr("MAIN MENU"),                                page: Qt.resolvedUrl("../Pages/MainMenuPage.qml") },
        "INME": { name: qsTr("INSPECTION SETTINGS"),                      page: Qt.resolvedUrl("../Components/BurgerMenu.qml")},
    })

    /**
     * @brief Returns one field of an action definition.
     * @param actionID Action identifier, e.g. "BEAM".
     * @param field Field name ("name", "ligature" or "page").
     * @param defaultValue Value returned if the action or field is missing.
     * @return Field value or @p defaultValue.
     */
    function getValue(actionID, field, defaultValue) {
        if (actions[actionID] === undefined)
            return defaultValue
        if (actions[actionID][field] === undefined)
            return defaultValue
        return actions[actionID][field]
    }

    /**
     * @brief Changes one field of an existing action definition.
     * @param actionID Action identifier.
     * @param field Existing field name.
     * @param value New value.
     * @return @c true if the field existed and was changed.
     */
    function setValue(actionID, field, value) {
        if (actions[actionID] === undefined || actions[actionID][field] === undefined)
            return false
        actions[actionID][field] = value
        return true
    }
}
