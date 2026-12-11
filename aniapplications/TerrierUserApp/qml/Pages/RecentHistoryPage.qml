/**
 * @file      qml/Pages/RecentHistoryPage.qml
 * @brief     Results page listing recent tests with chemistry, grade match, notes, and spectrum views.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Window
import QtQuick.Controls.Fusion
import Terrier

Item {
    id: root
    /** @brief Data passed in by PageManager. */
    property var pageData
    /** @brief Page title. */
    property string title: qsTr("Results")
    /** @brief Allows swiping between results (disabled while an overlay is open). */
    property bool scrollingEnabled: true
    /** @brief Shows the image viewer for the current result. */
    property bool showImages: false
    /** @brief Shows the notes panel for the current result. */
    property bool showNotes: false
    /** @brief Grade data of the current result. */
    property var gradeData: []

    ListView {
        id: resultsList
        anchors.fill: parent
        model: AppInterface.resultsModel
        spacing: 0
        orientation: ListView.Horizontal
        boundsBehavior: Flickable.StopAtBounds
        snapMode: ListView.SnapOneItem
        highlightRangeMode: ListView.StrictlyEnforceRange
        layoutDirection: Qt.RightToLeft
        interactive: root.scrollingEnabled && !!AppShell.mainApp && !AppShell.mainApp.navMenuOpen && !AppShell.mainApp.settingsMenuOpen && !AppShell.mainApp.favoritesOpen

        /** @brief Index shown before the last swipe, used to decide paging direction. */
        property int previousIndex: 0
        /** @brief Number of remaining results that triggers loading more. */
        property int trigger: AppInterface.triggerThreshold

        onCurrentIndexChanged: {
            if (currentIndex === 0) {
                previousIndex = 0
                return
            }
            if (currentIndex > previousIndex) {
                previousIndex = currentIndex
                if (count - currentIndex === trigger)
                    AppInterface.addRecordto()
            } else if (currentIndex < previousIndex) {
                previousIndex = currentIndex
                if (count - currentIndex === (count - trigger))
                    AppInterface.removeRecord()
            }
        }

        Connections {
            target: AppInterface.analysis
            /**
             * @brief Handles initial data ready.
             */
            function onInitialDataReady(recordCount) {
                resultsList.previousIndex = 0
                resultsList.currentIndex = 0
                resultsList.positionViewAtIndex(0, ListView.Contain)
                if (AppShell.window)
                    AppShell.window.isBusyIndicator = false
            }
        }

        delegate: Rectangle{
            id: resultDelegate

            required property int index
            required property var gradeMatch
            required property var testErrorInfo
            required property var userFactorName
            required property var table
            required property var subHeader
            required property var testInfo
            required property var chartData


            width: ListView.view.width
            height: ListView.view.height
            color: Styles.theme.cardBackground

            /** @brief Shows this result's images. */
            property bool showImages: false
            /** @brief Shows this result's spectrum chart. */
            property bool showChart: false
            /** @brief Shows this result's notes. */
            property bool showNotes: false
            /** @brief Grade match candidates of this result. */
            property var resultGradeMatches: gradeMatch || []
            /** @brief Whether the grade match / user factor details are expanded. */
            property bool dropdownExpanded: false
            /** @c true if this result reports a test error. */
            readonly property bool hasError: testErrorInfo !== "undefined"  && testErrorInfo !== null && String(testErrorInfo).trim().length > 0
                                             && String(testErrorInfo).trim().toLowerCase() !== "no error"
            /** @brief Error text of this result, or empty. */
            readonly property string errorMessage: hasError ? String(testErrorInfo).trim() : ""

            onHasErrorChanged: {
                dropdownExpanded = false
            }

            Column {
                id: mainContent

                anchors.fill: parent
                spacing: 0

                Rectangle {
                    id: gradeHeader

                    width: parent.width
                    height: Styles.theme.scaleHeight(44)
                    color: Styles.theme.cardBackgroundColor
                    visible: resultDelegate.resultGradeMatches && resultDelegate.resultGradeMatches.length > 0
                    /** @brief Index of the selected grade match candidate. */
                    property int selectedGradeIndex: 0

                    Row {
                        anchors.fill: parent
                        spacing: 0

                        Item {
                                width: Styles.theme.scaleWidth(8)
                                height: parent.height
                            }

                        Rectangle {
                            width: Styles.theme.scaleWidth(36)
                            height: parent.height
                            color: Styles.theme.cardBackgroundColor

                            Text {
                                anchors.centerIn: parent
                                text: "\u2039"
                                font.pixelSize: 30
                                color: Styles.color.slateGray
                            }

                            MouseArea {
                                anchors.fill: parent

                                onClicked: {
                                    if (gradeList.currentIndex > 0)
                                        gradeList.decrementCurrentIndex()
                                }
                            }
                        }

                        ListView {
                            id: gradeList

                            width: Styles.theme.scaleWidth(196)
                            height: parent.height
                            orientation: ListView.Horizontal
                            spacing: Styles.theme.scaleWidth(10)
                            clip: true
                            boundsBehavior: Flickable.StopAtBounds
                            model: resultDelegate.resultGradeMatches
                            currentIndex: count > 0 ? 0 : -1

                            delegate: Rectangle {
                                id: gradeItem

                                required property var modelData
                                required property int index


                                width: Styles.theme.scaleWidth(48)
                                height: Styles.theme.scaleHeight(20)
                                anchors.verticalCenter: parent ? parent.verticalCenter : undefined
                                radius: 3
                                color: gradeItem.index === gradeList.currentIndex ? resultDelegate.hasError ? Styles.color.redbar : Styles.color.green : Styles.color.transparent

                                Row {
                                    id: gradeContent
                                    anchors.centerIn: parent
                                    spacing: 1

                                    AppText {
                                        text: gradeItem.modelData.gradeName || ""
                                        color: gradeItem.index === gradeList.currentIndex ? Styles.color.textLight : resultDelegate.hasError ? Styles.color.redbar : Styles.color.greentext
                                        font.pixelSize: 14
                                        font.bold: true
                                        verticalAlignment: Text.AlignVCenter
                                    }

                                    AppText {
                                        text: gradeItem.modelData.matchNumberNew !== undefined && gradeItem.modelData.matchNumberNew !== null ? Number(modelData.matchNumberNew).toFixed(2) : ""
                                        color: gradeItem.index === gradeList.currentIndex ? Styles.color.textLight : resultDelegate.hasError ? Styles.color.redbar : Styles.color.greentext
                                        font.pixelSize: 7
                                        font.bold: true
                                        verticalAlignment: Text.AlignTop
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent

                                    onClicked: {
                                        gradeList.currentIndex = gradeItem.index
                                        gradeHeader.selectedGradeIndex = gradeItem.index
                                    }
                                }
                            }

                            onCurrentIndexChanged: {
                                gradeHeader.selectedGradeIndex = currentIndex
                                updateGradePosition()
                            }

                            property real itemStep: Styles.theme.scaleWidth(48) + spacing
                            property int visibleItemCount: Math.max(1, Math.floor((width + spacing) / itemStep))
                            property int maxFirstVisibleIndex: Math.max(0, count - visibleItemCount)
                            property int firstVisibleIndex: 0

                            function updateGradePosition() {
                                if (currentIndex < 0 || count <= 0)
                                    return

                                if (count <= visibleItemCount) {
                                    firstVisibleIndex = 0
                                    contentX = 0
                                    return
                                }
                                if (currentIndex < firstVisibleIndex)
                                    firstVisibleIndex = currentIndex
                                else if (currentIndex >= firstVisibleIndex + visibleItemCount)
                                    firstVisibleIndex = currentIndex - visibleItemCount + 1

                                firstVisibleIndex = Math.max(0, Math.min(firstVisibleIndex, maxFirstVisibleIndex))
                                contentX = firstVisibleIndex * itemStep
                            }
                        }

                        Rectangle {
                            width: Styles.theme.scaleWidth(36)
                            height: parent.height
                            color: Styles.theme.cardBackgroundColor

                            Text {
                                anchors.centerIn: parent
                                text: "\u203A"
                                font.pixelSize: 30
                                color: Styles.color.slateGray
                            }

                            MouseArea {
                                anchors.fill: parent

                                onClicked: {
                                    if (gradeList.currentIndex < gradeList.count - 1) {
                                        gradeList.incrementCurrentIndex()
                                    }
                                }
                            }
                        }

                        Item {
                               width: Styles.theme.scaleWidth(6)
                               height: parent.height
                           }
                    }
                }


                Column {
                    id: resultStatusPanel
                    width: parent.width
                    spacing: Styles.theme.scaleHeight(3)

                    // PASS / FAIL status bar.
                    Rectangle {
                        id: resultStatusBar
                        width: parent.width - Styles.theme.scaleWidth(8)
                        height: Styles.theme.scaleHeight(36)
                        anchors.horizontalCenter: parent.horizontalCenter
                        color: resultDelegate.hasError ? Styles.color.failRed : Styles.color.passGreen

                        AppText {
                            anchors {
                                left: parent.left
                                right: moreButton.left
                                leftMargin: Styles.theme.scaleWidth(12)
                                rightMargin: Styles.theme.scaleWidth(6)
                                verticalCenter: parent.verticalCenter
                            }

                            text: resultDelegate.hasError ? qsTr("Fail") : qsTr("PASS")

                            color: Styles.color.textLight
                            font.bold: true
                            font.pixelSize: Styles.fontSize.navButtonText
                            elide: Text.ElideRight
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        Rectangle {
                            id: moreButton
                            width: Styles.theme.scaleWidth(32)
                            height: parent.height
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            color: Styles.color.transparent

                            AppText {
                                anchors.centerIn: parent
                                text: Styles.icons.menuDots
                                color: Styles.color.white
                                font.pixelSize: Styles.fontSize.navButtonText
                                font.family: Styles.font.awesome_6_pro_regular
                                font.bold: true
                            }

                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    if (actionsPopup.visible){
                                        actionsPopup.close()
                                    }
                                    else{
                                        actionsPopup.open()
                                    }
                                }
                            }
                        }
                    }


                    Rectangle {
                        id: errorDropdown

                        width: parent.width - Styles.theme.scaleWidth(8)

                        anchors.horizontalCenter: parent.horizontalCenter

                        height: errorHeader.height + (!resultDelegate.hasError && resultDelegate.dropdownExpanded  && resultDelegate.userFactorName !== "undefined"
                                && resultDelegate.userFactorName !== null && String(resultDelegate.userFactorName).trim().length > 0 && String(resultDelegate.userFactorName).trim().toLowerCase() !== "null"
                                && String(resultDelegate.userFactorName).trim().toLowerCase() !== "undefined" ? gradeMatchRow.height : 0)

                        color: Styles.theme.tableHeader
                        border.color: Styles.theme.tableBorder
                        border.width: 1
                        radius: Styles.theme.scaleWidth(2)
                        clip: true

                        Behavior on height {
                            NumberAnimation {
                                duration: 180
                            }
                        }

                        Column {
                            anchors {
                                left: parent.left
                                right: parent.right
                                top: parent.top
                            }
                            spacing: 0

                            Item {
                                id: errorHeader

                                width: parent.width
                                height: Styles.theme.scaleHeight(36)

                                AppText {
                                    anchors {
                                        left: parent.left
                                        right: errorArrow.left
                                        leftMargin: Styles.theme.scaleWidth(12)
                                        rightMargin: Styles.theme.scaleWidth(6)
                                        verticalCenter: parent.verticalCenter
                                    }

                                    text: {
                                        if (resultDelegate.hasError){
                                            return resultDelegate.errorMessage
                                        }

                                        if (resultDelegate.userFactorName !== "undefined" && resultDelegate.userFactorName !== null && String(resultDelegate.userFactorName).trim().length > 0
                                        && String(resultDelegate.userFactorName).trim().toLowerCase() !== "null" && String(resultDelegate.userFactorName).trim().toLowerCase() !== "undefined") {
                                            return qsTr("UserFactorName: %1").arg(String(resultDelegate.userFactorName).trim())
                                        }

                                        return qsTr("No grade match")
                                    }

                                    color: Styles.theme.tableTextColor
                                    font.pixelSize: Styles.fontSize.navButtonText
                                    elide: Text.ElideRight
                                    verticalAlignment: Text.AlignVCenter
                                }

                                AppText {
                                    id: errorArrow
                                    anchors {
                                        right: parent.right
                                        rightMargin: Styles.theme.scaleWidth(12)
                                        top: parent.top
                                        topMargin: 3
                                        verticalCenter: parent.verticalCenter

                                    }

                                    visible: !resultDelegate.hasError && resultDelegate.userFactorName !== "undefined" && resultDelegate.userFactorName !== null  && String(resultDelegate.userFactorName).trim().length > 0
                                             && String(resultDelegate.userFactorName).trim().toLowerCase() !== "null" && String(resultDelegate.userFactorName).trim().toLowerCase() !== "undefined"

                                    text: resultDelegate.dropdownExpanded ? Styles.icons.down : Styles.icons.up
                                    color: Styles.theme.tableTextColor
                                    font.pixelSize: Styles.fontSize.navButtonText
                                }

                                MouseArea {
                                    anchors.fill: parent

                                    onClicked: {
                                        if (resultDelegate.hasError) {
                                            resultDelegate.dropdownExpanded = false
                                            return
                                        }
                                        if (resultDelegate.userFactorName === "undefined" || resultDelegate.userFactorName === null || String(resultDelegate.userFactorName).trim().length === 0 ||
                                            String(resultDelegate.userFactorName).trim().toLowerCase() === "null" || String(resultDelegate.userFactorName).trim().toLowerCase() === "undefined") {
                                            resultDelegate.dropdownExpanded = false
                                            return
                                        }
                                        resultDelegate.dropdownExpanded = !resultDelegate.dropdownExpanded
                                    }
                                }
                            }

                            Item {
                                id: gradeMatchRow
                                width: parent.width
                                height: Styles.theme.scaleHeight(36)
                                visible: !resultDelegate.hasError  && resultDelegate.dropdownExpanded && resultDelegate.userFactorName !== "undefined" && resultDelegate.userFactorName !== null && String(resultDelegate.userFactorName).trim().length > 0
                                         && String(resultDelegate.userFactorName).trim().toLowerCase() !== "null" && String(resultDelegate.userFactorName).trim().toLowerCase() !== "undefined"

                                AppText {
                                    anchors {
                                        fill: parent
                                        leftMargin: Styles.theme.scaleWidth(12)
                                        rightMargin: Styles.theme.scaleWidth(12)
                                    }
                                    text: qsTr("No grade match")
                                    color: Styles.theme.tableTextColor
                                    font.pixelSize: Styles.fontSize.navButtonText
                                    elide: Text.ElideRight
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }
                }


                Rectangle {
                    id: chemistryContainer
                    width: parent.width
                    height: Math.max(0, parent.height -  resultStatusPanel.height - (gradeHeader.visible ? gradeHeader.height : 0))
                    clip: true
                    visible: !resultDelegate.showImages

                    ChemistryTable {
                        anchors.fill: parent
                        tableModel: resultDelegate.table
                        chemistryTableRef: AppInterface.chemistryTable
                        subHeaderText: resultDelegate.subHeader
                    }
                }
            }

            Popup {
                id: actionsPopup
                parent: Overlay.overlay
                width: Styles.theme.scaleWidth(180)
                height: Styles.theme.scaleHeight(180)
                padding: Styles.theme.scaleWidth(6)
                modal: false
                focus: true
                closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

                x: {
                    if (!Overlay.overlay){
                        return 0
                    }

                    var point = resultStatusBar.mapToItem(Overlay.overlay,resultStatusBar.width - width - Styles.theme.scaleWidth(4),  0)
                    return Math.max(Styles.theme.scaleWidth(4), Math.min(point.x, Overlay.overlay.width - width - Styles.theme.scaleWidth(4)))
                }

                y: {
                    if (!Overlay.overlay)
                        return 0

                    var point = resultStatusPanel.mapToItem(Overlay.overlay, 0, resultStatusPanel.height)
                    return Math.max(Styles.theme.scaleHeight(4), Math.min( point.y + Styles.theme.scaleHeight(4),Overlay.overlay.height - height - Styles.theme.scaleHeight(4)))
                }

                background: Rectangle {
                    color: Styles.theme.cardBackground
                    radius: Styles.theme.scaleWidth(5)
                    border.color: Styles.theme.tableBorder
                    border.width: 1
                }

                contentItem: Column {
                    spacing: 0

                    Item {
                        width: parent.width
                        height: Styles.theme.scaleHeight(46)

                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: Styles.theme.scaleWidth(10)
                            spacing: Styles.theme.scaleWidth(10)

                            AppText {
                                anchors.verticalCenter: parent.verticalCenter
                                text: Styles.icons.camera
                                color: Styles.color.textColorDarkMode
                                font {
                                    pixelSize: Styles.fontSize.header
                                    family: Styles.font.awesome_6_pro_regular
                                }
                            }

                            AppText {
                                anchors.verticalCenter: parent.verticalCenter
                                text: qsTr("Camera")
                                color: Styles.color.textColorDarkMode
                                font.pixelSize: Styles.fontSize.section
                            }
                        }

                        MouseArea {
                            anchors.fill: parent

                            onClicked: {
                                actionsPopup.close()
                                resultDelegate.showImages = true
                            }
                        }
                    }

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: Styles.theme.tableBorder
                    }

                    Item {
                        width: parent.width
                        height: Styles.theme.scaleHeight(46)

                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: Styles.theme.scaleWidth(10)
                            spacing: Styles.theme.scaleWidth(10)

                            AppText {
                                anchors.verticalCenter: parent.verticalCenter
                                text: Styles.icons.spectrum
                                color: Styles.color.textColorDarkMode
                                font {
                                    pixelSize: Styles.fontSize.header
                                    family: Styles.font.awesome_6_pro_regular
                                }
                            }

                            AppText {
                                anchors.verticalCenter: parent.verticalCenter
                                text: qsTr("Spectrum")
                                color: Styles.color.textColorDarkMode
                                font.pixelSize: Styles.fontSize.section
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                actionsPopup.close()
                                root.scrollingEnabled = false
                                resultDelegate.showChart = true
                            }
                        }
                    }

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: Styles.theme.tableBorder
                    }

                    Item {
                        width: parent.width
                        height: Styles.theme.scaleHeight(46)

                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: Styles.theme.scaleWidth(10)
                            spacing: Styles.theme.scaleWidth(10)

                            AppText {
                                anchors.verticalCenter: parent.verticalCenter
                                text: Styles.icons.notes
                                color: Styles.color.textColorDarkMode
                                font {
                                    pixelSize: Styles.fontSize.header
                                    family: Styles.font.awesome_6_pro_regular
                                }
                            }

                            AppText {
                                anchors.verticalCenter: parent.verticalCenter
                                text: qsTr("Notes")
                                color: Styles.color.textColorDarkMode
                                font.pixelSize: Styles.fontSize.section
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                actionsPopup.close()
                                resultDelegate.showNotes = true
                            }
                        }
                    }
                }
            }

            /**
             * @brief Image viewer overlay, created only while showImages is true.
             * @details Can be closed using the Close button.
             */
            Loader {
                anchors.fill: parent
                z: 10
                active: resultDelegate.showImages
                sourceComponent: Rectangle {
                    color: Styles.theme.cardBackground

                    Column {
                        anchors.fill: parent
                        spacing: Styles.theme.scaleHeight(20)

                        // Close button to hide the image viewer
                        Button {
                            text: "Close"
                            width: Styles.theme.scaleWidth(80)
                            anchors.horizontalCenter: parent.horizontalCenter
                            onClicked: {
                                resultDelegate.showImages = false
                            }
                        }
                        // Image display container
                        Rectangle {
                            width: parent.width
                            height: parent.height - Styles.theme.scaleHeight(100)
                            color: Styles.color.transparent

                            Image {
                                anchors.fill: parent
                                // Decode at display size instead of the full image resolution.
                                sourceSize.width: width
                                sourceSize.height: height
                                source: "qrc:/img2.png"
                            }
                        }
                    }
                }
            }

            /** @brief Notes overlay, created only while showNotes is true. */
            Loader {
                anchors.fill: parent
                z: 20
                active: resultDelegate.showNotes
                sourceComponent: NotesPanel {
                    notesData: resultDelegate.testInfo
                    onCloseNotes: {
                        resultDelegate.showNotes = false
                    }
                }
            }

            /** @brief Spectrum overlay, created only while showChart is true (charts are costly to build). */
            Loader {
                anchors.fill: parent
                z: 20
                active: resultDelegate.showChart
                sourceComponent: SpectrumChart {
                    graphData: resultDelegate.chartData
                    onBackClicked: {
                        root.scrollingEnabled = !root.scrollingEnabled
                        resultDelegate.showChart = false
                    }
                }
            }
        }
    }
}
