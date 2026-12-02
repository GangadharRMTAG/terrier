/**
 * @file      qml/Pages/TestingMenuPage.qml
 * @brief     Menu page listing the items of a selected testing section.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import Terrier

Item {
    id: root
    objectName: "TestingMenuPage"
    /** @brief Page title (the section title). */
    property string title: root.sectionTitle

    /** @brief Rows to show: array of {title, icon, actionID, sectionTitle, disabledRow}. */
    property var menuItems: []
    /** @brief Title of the section being shown. */
    property string sectionTitle: "Testing"
    /** @brief Page manager used to open the selected page. */
    property var pageManager: null

    /** @brief Data passed in by PageManager ({sectionTitle, menuItems}). */
    property var pageData: ({})

    onPageDataChanged: {
        if (pageData) {
            sectionTitle = pageData.sectionTitle || "Testing"
            menuItems = pageData.menuItems || []
        }
    }

    /**
     * @brief Returns the icon glyph for an action.
     * @param actionID Action identifier.
     * @return Icon glyph.
     */
    function getItemIcon(actionID) {
        switch (actionID) {
        case "MDSP": return Styles.icons.target
        case "MUTT": return Styles.icons.play
        case "BEAM": return Styles.icons.spectrum
        case "TSTF": return Styles.icons.notes
        case "EXPO": return Styles.icons.chartline
        case "USEF": return Styles.icons.target
        case "GMCH": return Styles.icons.chartline
        default: return Styles.icons.target
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Styles.theme.burgerMenuBackgrond
    }

    Column {
        anchors.fill: parent
        spacing: 0

        Header {
            id: header
            width: parent.width
            title: root.title
            titleIcon: Styles.icons.target
            backgroundColor: Styles.theme.burgerMenuBackgrond
            textColor: Styles.color.textDark
            onBackClicked: {
                mainApp.pageManager.popAction()
            }
            onCloseClicked: {
                mainApp.pageManager.popAction()
            }
        }

        ListView {
            id: testingList
            width: parent.width
            height: parent.height - header.height
            clip: true
            spacing: 0
            boundsBehavior: Flickable.StopAtBounds
            model: root.menuItems

            delegate: FlatButton {
                id: optionRow

                required property var modelData
                required property int index


                width: testingList.width
                height: permitted ? Styles.theme.scaleHeight(44) : 0

                label: modelData.title

                /** @c true if the logged-in user may open this row. */
                property bool permitted: modelData.actionID === "" || AppInterface.analysis.hasActionPermission(modelData.actionID)
                disabled: modelData.disabledRow
                enabled: permitted && !disabled
                visible: permitted

                showIcon: modelData.sectionTitle !== "Method"
                labelImg: modelData.icon || root.getItemIcon(modelData.actionID)

                isArrow: modelData.sectionTitle !== "Method"
                iconName: Styles.icons.rightArrow

                isSection: true
                isLast: index === testingList.count - 1

                onClicked: {
                    console.log("Section option selected:", modelData.sectionTitle, modelData.title, modelData.actionID)

                    if (modelData.sectionTitle === "Method" && modelData.actionID === "") {
                        AppInterface.methodListVm.setCurrentMethod(modelData.title)
                        mainApp.pageManager.popAction()
                        return
                    }

                    if (modelData.actionID !== "") {
                        mainApp.pageManager.pushAction(modelData.actionID)
                        return
                    }
                }
            }
        }
    }
}
