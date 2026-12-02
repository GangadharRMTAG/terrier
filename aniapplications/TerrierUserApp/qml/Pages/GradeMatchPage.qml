/**
 * @file      qml/Pages/GradeMatchPage.qml
 * @brief     Settings page for grade match libraries, tramp, compare, and pass/fail options.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Terrier

SettingsPage{
    id: gradeMatchPage
    objectName: "GradeMatchPage"
    pageData: AppInterface.settings.gradeMatchSettings

    /** @brief Family of the current method (overrides the base value to follow method changes). */
    property string _methodFamily: AppInterface.methodListVm.methodFamily
    /** @brief Shows only the pass/fail grade match option. */
    property bool showGMPassFailOptionOnly: false
    /** @brief Shows the pass/fail option together with the match settings. */
    property bool showGMPassFailOptionOnlyWithMatchSettings: true

    /** @brief Grade libraries available on the device. */
    property var deviceGradeLibraries: []
    /** @brief Tramp libraries available on the device. */
    property var deviceTrampLibraries: []
    /** @brief Grade libraries selected for matching. */
    property var selectedGradeLibraries: []
    /** @brief Selected tramp library. */
    property string selectedTrampLibrary: ""

    /** @brief Grade compare options offered in the compare popup. */
    property var gradeCompareArray: [qsTr("Best Match"), qsTr("Pass/Fail Grade"), qsTr("Selected Grade"), qsTr("None")]

    Component.onCompleted: {
        AppInterface.analysis.refreshGradeMatchSettings()
        Qt.inputMethod.hide()
    }

    Connections {
        target: gradeMatchPage

        function onDataLoaded() {
            gradeMatchPage.loadPageData()
        }
    }

    Connections {
        target: AppInterface.analysis
        function onGradeLibrariesReceived(data)
        {
            if(!data.gradeLibraries){
                return
            }

            deviceGradeLibraries =data.gradeLibraries.split(",")
            gradeLibraryModel.clear()

            selectedGradeLibraries = (pageData && pageData.gradeMatchOptions && pageData.gradeMatchOptions.gradeLibrary)? pageData.gradeMatchOptions.gradeLibrary.slice():[]
            for(let i = 0; i < deviceGradeLibraries.length;i++)
            {
                let libraryName = deviceGradeLibraries[i].trim()
                gradeLibraryModel.append({ "name": libraryName, "checked": selectedGradeLibraries.indexOf(libraryName) !== -1 })
            }
            gradeLibrariesPopup.open()
        }


        function onTrampLibrariesReceived(data)
        {
            if (!data || !data.trampLibraries)
                return

            deviceTrampLibraries = data.trampLibraries.split(",")
            trampLibrariesModel.clear()
            for (let i = 0; i < deviceTrampLibraries.length; i++)
            {
                let libraryName = deviceTrampLibraries[i].trim()
                if (libraryName.length === 0)
                    continue
                trampLibrariesModel.append({"name": libraryName})
            }
            let currentLibrary = ""
            if (pageData && pageData.gradeMatchOptions && pageData.gradeMatchOptions.trampLibrary){
                currentLibrary = String( pageData.gradeMatchOptions.trampLibrary )
            }

            if (currentLibrary !== "")
            {
                let found = false
                for (let j = 0; j < trampLibrariesModel.count; j++){
                    if (String(trampLibrariesModel.get(j).name) === currentLibrary)
                    {
                        found = true
                        break
                    }
                }
                if (!found)
                {
                    trampLibrariesModel.append({  "name": currentLibrary })
                }
            }

            trampPopup.selectedIndex = -1
            for (let k = 0; k < trampLibrariesModel.count; k++)
            {
                if (String(trampLibrariesModel.get(k).name ) === currentLibrary)
                {
                    trampPopup.selectedIndex = k
                    break
                }
            }


            for (let m = 0;  m < trampLibrariesModel.count; m++){
                console.log("TRAMP MODEL:",m,String( trampLibrariesModel.get(m).name ) )
            }
            trampPopup.open()
        }


        function onGradeListByBaseReceived(data)
        {
            gradeBaseModel.clear()
            if (!data)
                return
            let gradeData = data
            if (data.gradeListByBase)
                gradeData = data.gradeListByBase

            let baseList = Object.keys(gradeData)
            for (let i = 0; i < baseList.length; ++i) {
                let baseName = String(baseList[i]).trim()

                if (baseName === "")
                    continue

                gradeBaseModel.append({
                    "baseName": baseName,
                    "sourceKey": baseList[i]
                })
            }
            passFailPopup.open()
        }
    }


    currentPageData: {
        "gradeMatchOptions": {
            "forceLoad":
                gradeMatchPage._pageDataOriginal.gradeMatchOptions.forceLoad,

            "gradeMatch": {
                "matchParams": {
                    "cutOff": Number(showMatchNo.textValue),
                    "nSigma": spinNSigma.value
                },
                "numberOfMatch": spinNoOfMatches.value,
                "gradeMessage": chkGradeMessage.checked,
                "nominalChemistry": chkNominalChem.checked,
                "matchPseudoElement": chkMatchPseudoElement.checked,
                "matchScale":gradeMatchPage._pageDataOriginal.gradeMatchOptions.gradeMatch.matchScale,
                "showMatchNumber": chkMatchNumber.checked
            },
            "passFail": {
                "matchParams": {
                    "cutOff": Number(showMatch.textValue),
                    "nSigma": passFailspinNSigma.value
                },
                "showMatchNumber": chkMatchNumber.checked,
                "grade": butPassFailGradeSpec.text
            },
            "gradeCompare": {
                "selected": gradeCompare.textPulldown,
                "grade": butGradeCompareSpec.text
            },
            "gradeLibrary": gradeMatchPage._pageDataOriginal.gradeMatchOptions.gradeLibrary,
            "trampLibrary": trampLibrary.textPulldown
        }
    }

    /** @brief Guards refreshCurrentPageData() against re-entrance. */
    property bool refreshingCurrentPageData: false

    /** @brief Re-assigns a copy of currentPageData so bindings see in-place edits. */
    function refreshCurrentPageData()
    {
        if (refreshingCurrentPageData)
            return

        refreshingCurrentPageData = true
        currentPageData = JSON.parse(JSON.stringify(currentPageData))
        refreshingCurrentPageData = false
    }

    /** @brief Stores the edited grade match settings and sends them to the middleware. */
    function doSave()
    {
        if (!currentPageData)
            return
        AppInterface.settings.gradeMatchSettings = currentPageData
        AppInterface.analysis.setGradeMatchSettings(currentPageData)
    }

    Component.onDestruction: {
        doSave()
    }

    Column {
        id: mainColumn
        anchors.fill: parent
        spacing: 0

        Header {
            id: header
            width: parent.width
            title: qsTr("Grade Match")
            titleIcon: Styles.icons.target
            backgroundColor: Styles.color.white
            textColor: Styles.color.pureBlack
            onBackClicked: {
                gradeMatchPage.saveChanges()
                mainApp.pageManager.popAction()
            }
            onCloseClicked: {
                gradeMatchPage.saveChanges()
                mainApp.pageManager.popAction()
            }
        }

        Flickable {
            id: pageFlickable
            width: parent.width
            height: gradeMatchPage.height - Styles.theme.scaleHeight(44)
            clip: true
            contentWidth: width
            contentHeight: pageContent.childrenRect.height + Styles.theme.scaleHeight(80)
            flickableDirection: Flickable.VerticalFlick
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
            }

            Column {
                id: pageContent
                width: parent.width
                height: childrenRect.height
                spacing: Styles.theme.scaleHeight(4)
                bottomPadding: Styles.theme.scaleHeight(80)

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(38)
                    color: Styles.color.tableHeaderBackground

                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: qsTr("Grade Libraries")
                        color: Styles.theme.darkShade
                        font.pixelSize: Styles.fontSize.pageSection
                    }
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(58)
                    color: Styles.color.transparent

                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }
                        text: { var libraries = gradeMatchPage.selectedGradeLibraries
                            if (libraries.length === 0)
                                return qsTr("Select Grade Library")
                            if (libraries.length === 1)
                                return libraries[0]
                            return qsTr("Multiple")
                        }

                        color: Styles.theme.darkShade
                        font.pixelSize: Styles.fontSize.item
                    }

                    AppText {
                        anchors {
                            right: parent.right
                            rightMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: ">"
                        color: Styles.color.pureBlackColor
                        font.pixelSize: Styles.theme.scaleHeight(22)
                    }

                    MouseArea {
                        anchors.fill: parent

                        onClicked: {
                            AppInterface.analysis.getGradeLibrariesList()
                        }
                    }
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(38)
                    color: Styles.color.tableHeaderBackground

                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: qsTr("Residuals")
                        color: Styles.theme.darkShade
                        font.pixelSize: Styles.fontSize.pageSection
                    }
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(58)
                    color: Styles.color.transparent

                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: {
                            var value = ""
                            if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions) {
                                value = currentPageData.gradeMatchOptions.trampLibrary
                            }
                            if (value === undefined ||value === null ||String(value).trim() === "") {
                                value = selectedTrampLibrary
                            }
                            if (value === undefined || value === null || String(value).trim() === "") {
                                return qsTr("None")
                            }
                            return String(value)
                        }

                        color: Styles.theme.darkShade
                        font.pixelSize: Styles.fontSize.item
                    }

                    AppText {
                        anchors {
                            right: parent.right
                            rightMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: "☷"
                        color: Styles.color.pureBlackColor
                        font.pixelSize: Styles.theme.scaleHeight(24)
                    }

                    MouseArea {
                        anchors.fill: parent

                        onClicked: {
                            AppInterface.analysis.getTrampLibrariesList()
                        }
                    }
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(38)
                    color: Styles.color.tableHeaderBackground

                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: qsTr("Grade Compare")
                        color: Styles.theme.darkShade
                        font.pixelSize: Styles.fontSize.pageSection
                    }
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(58)
                    color: Styles.color.transparent

                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeCompare? gradeMatchPage.currentPageData.gradeMatchOptions.gradeCompare.selected : ""
                        color: Styles.theme.darkShade
                        font.pixelSize: Styles.fontSize.item
                    }

                    AppText {
                        anchors {
                            right: parent.right
                            rightMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: "☷"
                       color: Styles.color.pureBlackColor
                        font.pixelSize: Styles.theme.scaleHeight(24)
                    }

                    MouseArea {
                        anchors.fill: parent

                        onClicked: {
                            gradeMatchPage.loadGradeCompare()
                            gradeComparePopup.selectedValue = gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeCompare ? String( gradeMatchPage.currentPageData.gradeMatchOptions.gradeCompare.selected) : ""
                            gradeComparePopup.open()
                        }
                    }
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(38)
                    color: Styles.color.tableHeaderBackground

                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: qsTr("Pass Fail")
                        color: Styles.theme.darkShade
                        font.pixelSize: Styles.fontSize.pageSection
                    }
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(58)
                    color: Styles.color.transparent

                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.passFail ? gradeMatchPage.currentPageData.gradeMatchOptions.passFail.grade : ""
                        color: Styles.theme.darkShade
                        font.pixelSize: Styles.fontSize.item
                    }

                    AppText {
                        anchors {
                            right: parent.right
                            rightMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: ">"
                        color: Styles.color.pureBlackColor
                        font.pixelSize: Styles.theme.scaleHeight(28)
                    }

                    MouseArea {
                        anchors.fill: parent

                        onClicked: {
                            AppInterface.analysis.getGradeListByBase()
                        }
                    }
                }

                Rectangle {
                    width: parent.width
                    height: 1
                    color: Styles.color.tableRowSeparator
                }

                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(58)
                    color: Styles.color.transparent
                    visible: gradeMatchPage._methodFamily === "alloy"

                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: qsTr("Pass if Match No <")
                        color: Styles.theme.darkShade
                        font.pixelSize: Styles.fontSize.item
                    }

                    TextInputField {
                        id: showMatch

                        anchors {
                            right: parent.right
                            rightMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        textWidth: Styles.theme.scaleWidth(120)
                        textHeight: Styles.theme.scaleHeight(44)
                        inputMethodHints: Qt.ImhDigitsOnly
                        textValue: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.passFail && gradeMatchPage.currentPageData.gradeMatchOptions.passFail.matchParams? String( gradeMatchPage.currentPageData.gradeMatchOptions .passFail.matchParams.cutOff): ""

                        onTextValueChanged: {
                            if (gradeMatchPage.refreshingCurrentPageData)
                                return

                            if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.passFail && gradeMatchPage.currentPageData.gradeMatchOptions.passFail.matchParams) {
                                currentPageData.gradeMatchOptions .passFail.matchParams.cutOff = Number(textValue)
                            }
                        }
                    }
                }

                Rectangle {
                     visible: gradeMatchPage._methodFamily === "alloy"
                    width: parent.width
                    height: 1
                    color: Styles.color.tableRowSeparator
                }


                Rectangle {
                    width: parent.width
                    height: Styles.theme.scaleHeight(58)
                    color: Styles.color.transparent
                    visible: gradeMatchPage._methodFamily === "alloy"

                    AppText {
                        anchors {
                            left: parent.left
                            leftMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        text: qsTr("nSigma")
                        color: Styles.theme.darkShade
                        font.pixelSize: Styles.fontSize.item
                    }

                    Row {
                        anchors {
                            right: parent.right
                            rightMargin: Styles.item.leftMargin
                            verticalCenter: parent.verticalCenter
                        }

                        spacing: 0

                        AppText {
                            width: Styles.theme.scaleWidth(45)
                            height: Styles.theme.scaleHeight(44)

                            text: "◀"
                            color: Styles.color.pureBlackColor
                            font.pixelSize: Styles.theme.scaleHeight(22)

                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter

                            MouseArea {
                                anchors.fill: parent

                                onClicked: {
                                    if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.passFail && gradeMatchPage.currentPageData.gradeMatchOptions.passFail.matchParams && gradeMatchPage.currentPageData.gradeMatchOptions.passFail.matchParams.nSigma > 0) {
                                        currentPageData.gradeMatchOptions.passFail.matchParams.nSigma--
                                        refreshCurrentPageData()
                                    }
                                }
                            }
                        }

                        Rectangle {
                            width: 1
                            height: Styles.theme.scaleHeight(44)
                            color: Styles.color.tableRowSeparator

                        }

                        AppText {
                            width: Styles.theme.scaleWidth(55)
                            height: Styles.theme.scaleHeight(44)

                            text: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.passFail && gradeMatchPage.currentPageData.gradeMatchOptions.passFail.matchParams ? gradeMatchPage.currentPageData.gradeMatchOptions .passFail.matchParams.nSigma: ""
                            color: Styles.color.pureBlackColor
                            font.pixelSize: Styles.theme.scaleHeight(22)
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        Rectangle {
                            width: 1
                            height: Styles.theme.scaleHeight(44)
                            color: Styles.color.tableRowSeparator
                        }

                        AppText {
                            width: Styles.theme.scaleWidth(45)
                            height: Styles.theme.scaleHeight(44)

                            text: "▶"
                            color: Styles.color.pureBlackColor
                            font.pixelSize: Styles.theme.scaleHeight(22)

                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter

                            MouseArea {
                                anchors.fill: parent

                                onClicked: {
                                    if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.passFail && gradeMatchPage.currentPageData.gradeMatchOptions.passFail.matchParams && gradeMatchPage.currentPageData.gradeMatchOptions.passFail.matchParams.nSigma < 10) {
                                        currentPageData.gradeMatchOptions.passFail.matchParams.nSigma++
                                        refreshCurrentPageData()
                                    }
                                }
                            }
                        }
                    }
                }

                Rectangle {
                     visible: gradeMatchPage._methodFamily === "alloy"
                    width: parent.width
                    height: 1
                    color: Styles.color.tableRowSeparator
                }

                Rectangle {
                    width: parent.width
                    height: gradeMatchColumn.height
                    color: Styles.color.transparent

                    Column {
                        id: gradeMatchColumn

                        width: parent.width
                        spacing: 0

                        Rectangle {
                            width: parent.width
                            height: Styles.theme.scaleHeight(38)
                            color: Styles.color.tableHeaderBackground

                            AppText {
                                anchors {
                                    left: parent.left
                                    leftMargin: Styles.item.leftMargin
                                    verticalCenter: parent.verticalCenter
                                }

                                text: qsTr("Grade Match")
                                color: Styles.theme.darkShade
                                font.pixelSize: Styles.fontSize.pageSection
                            }
                        }
                        CustomCheckBox {
                            id: chkGradeMessage

                            width: parent.width
                            height: Styles.theme.scaleHeight(52)

                            text: qsTr("Grade message")

                            checked: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch ? gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.gradeMessage : false

                            onClicked: {
                                if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch) {
                                    currentPageData.gradeMatchOptions.gradeMatch.gradeMessage = checked
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: Styles.color.tableRowSeparator
                        }
                        CustomCheckBox {
                            id: chkNominalChem
                            width: parent.width
                            height: Styles.theme.scaleHeight(52)
                            text: qsTr("Nominal chemistry")

                            checked: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch ? gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.nominalChemistry : false

                            onClicked: {
                                if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch) {
                                    currentPageData.gradeMatchOptions.gradeMatch.nominalChemistry = checked
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: Styles.color.tableRowSeparator
                        }
                        CustomCheckBox {
                            id: chkMatchPseudoElement
                            width: parent.width
                            height: Styles.theme.scaleHeight(52)
                            text: qsTr("Match Pseudo Element")

                            checked: gradeMatchPage.currentPageData &&gradeMatchPage.currentPageData.gradeMatchOptions &&gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch? gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.matchPseudoElement: false

                            onClicked: {
                                if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch) {
                                    currentPageData.gradeMatchOptions.gradeMatch.matchPseudoElement = checked
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: Styles.color.tableRowSeparator
                        }

                        Rectangle {
                            width: parent.width
                            height: Styles.theme.scaleHeight(58)
                            color: Styles.color.transparent


                            AppText {
                                anchors {
                                    left: parent.left
                                    leftMargin: Styles.item.leftMargin
                                    verticalCenter: parent.verticalCenter
                                }

                                text: qsTr("Show match No <")
                                color: Styles.theme.darkShade
                                font.pixelSize: Styles.fontSize.item
                            }

                            TextInputField {
                                id: showMatchNo
                                anchors {
                                    right: parent.right
                                    rightMargin: Styles.item.leftMargin
                                    verticalCenter: parent.verticalCenter
                                }

                                textWidth: Styles.theme.scaleWidth(120)
                                textHeight: Styles.theme.scaleHeight(44)
                                inputMethodHints: Qt.ImhDigitsOnly
                                textValue: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.matchParams ? String( gradeMatchPage.currentPageData.gradeMatchOptions .gradeMatch.matchParams.cutOff) : ""

                                onTextValueChanged: {
                                    if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.matchParams) {
                                        currentPageData.gradeMatchOptions .gradeMatch.matchParams.cutOff = Number(textValue)
                                    }
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: Styles.color.tableRowSeparator
                        }

                        Rectangle {
                            width: parent.width
                            height: Styles.theme.scaleHeight(58)
                            color: Styles.color.transparent


                            AppText {
                                anchors {
                                    left: parent.left
                                    leftMargin: Styles.item.leftMargin
                                    verticalCenter: parent.verticalCenter
                                }

                                text: qsTr("No of matches")
                                color: Styles.theme.darkShade
                                font.pixelSize: Styles.fontSize.item
                            }

                            Row {
                                anchors {
                                    right: parent.right
                                    rightMargin: Styles.item.leftMargin
                                    verticalCenter: parent.verticalCenter
                                }

                                spacing: 0

                                AppText {
                                    width: Styles.theme.scaleWidth(45)
                                    height: Styles.theme.scaleHeight(44)

                                    text: "◀"
                                    color:Styles.color.pureBlackColor
                                    font.pixelSize: Styles.theme.scaleHeight(22)

                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter

                                    MouseArea {
                                        anchors.fill: parent

                                        onClicked: {
                                            if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.numberOfMatch > 1) {
                                                currentPageData.gradeMatchOptions .gradeMatch.numberOfMatch--
                                                refreshCurrentPageData()
                                            }
                                        }
                                    }
                                }

                                Rectangle {
                                    width: 1
                                    height: Styles.theme.scaleHeight(44)
                                    color: Styles.color.tableRowSeparator
                                }

                                AppText {
                                    width: Styles.theme.scaleWidth(55)
                                    height: Styles.theme.scaleHeight(44)
                                    text: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch ? gradeMatchPage.currentPageData.gradeMatchOptions .gradeMatch.numberOfMatch : ""
                                    color:Styles.color.pureBlackColor
                                    font.pixelSize: Styles.theme.scaleHeight(22)
                                    font.bold: true

                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }

                                Rectangle {
                                    width: 1
                                    height: Styles.theme.scaleHeight(44)
                                    color: Styles.color.tableRowSeparator
                                }

                                AppText {
                                    width: Styles.theme.scaleWidth(45)
                                    height: Styles.theme.scaleHeight(44)
                                    text: "▶"
                                    color:Styles.color.pureBlackColor
                                    font.pixelSize: Styles.theme.scaleHeight(22)
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter

                                    MouseArea {
                                        anchors.fill: parent

                                        onClicked: {
                                            if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.numberOfMatch < 10) {
                                                currentPageData.gradeMatchOptions .gradeMatch.numberOfMatch++
                                                refreshCurrentPageData()
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: Styles.color.tableRowSeparator
                        }

                        Rectangle {
                            width: parent.width
                            height: Styles.theme.scaleHeight(58)
                            color: Styles.color.transparent

                            AppText {
                                anchors {
                                    left: parent.left
                                    leftMargin: Styles.item.leftMargin
                                    verticalCenter: parent.verticalCenter
                                }

                                text: qsTr("nSigma")
                                color: Styles.theme.darkShade
                                font.pixelSize: Styles.fontSize.item
                            }

                            Row {
                                anchors {
                                    right: parent.right
                                    rightMargin: Styles.item.leftMargin
                                    verticalCenter: parent.verticalCenter
                                }

                                spacing: 0

                                AppText {
                                    width: Styles.theme.scaleWidth(45)
                                    height: Styles.theme.scaleHeight(44)

                                    text: "◀"
                                    color: Styles.color.pureBlackColor
                                    font.pixelSize: Styles.theme.scaleHeight(22)

                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter

                                    MouseArea {
                                        anchors.fill: parent

                                        onClicked: {
                                            if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.matchParams && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.matchParams.nSigma > 0) {
                                                currentPageData.gradeMatchOptions .gradeMatch.matchParams.nSigma--
                                                refreshCurrentPageData()
                                            }
                                        }
                                    }
                                }

                                Rectangle {

                                    width: 1
                                    height: Styles.theme.scaleHeight(44)
                                    color: Styles.color.tableRowSeparator

                                }

                                AppText {
                                    width: Styles.theme.scaleWidth(55)
                                    height: Styles.theme.scaleHeight(44)
                                    text: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.matchParams ? gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.matchParams.nSigma : ""
                                    color: Styles.color.pureBlackColor
                                    font.pixelSize: Styles.theme.scaleHeight(22)
                                    font.bold: true
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }

                                Rectangle {
                                    width: 1
                                    height: Styles.theme.scaleHeight(44)
                                    color: Styles.color.tableRowSeparator
                                }

                                AppText {
                                    width: Styles.theme.scaleWidth(45)
                                    height: Styles.theme.scaleHeight(44)

                                    text: "▶"
                                    color: Styles.color.pureBlackColor
                                    font.pixelSize: Styles.theme.scaleHeight(22)

                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter

                                    MouseArea {
                                        anchors.fill: parent

                                        onClicked: {
                                            if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.matchParams && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.matchParams.nSigma < 10) {
                                                currentPageData.gradeMatchOptions.gradeMatch.matchParams.nSigma++
                                                refreshCurrentPageData()
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Rectangle {

                            width: parent.width
                            height: 1
                            color: Styles.color.tableRowSeparator
                        }

                        CustomCheckBox {
                            id: chkMatchNumber
                             visible: gradeMatchPage._methodFamily === "alloy"
                            width: parent.width
                            height: Styles.theme.scaleHeight(52)

                            text: qsTr("Show Match Number")

                            checked: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch ? gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.showMatchNumber : false

                            onClicked: {
                                if (gradeMatchPage.currentPageData &&gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch) {
                                    currentPageData.gradeMatchOptions.gradeMatch.showMatchNumber = checked
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: Styles.color.tableRowSeparator
                        }


                        Rectangle {
                            width: parent.width
                            height: Styles.theme.scaleHeight(38)
                            color: Styles.color.tableHeaderBackground

                            AppText {
                                anchors {
                                    left: parent.left
                                    leftMargin: Styles.item.leftMargin
                                    verticalCenter: parent.verticalCenter
                                }

                                text: qsTr("Match Number Scale")
                                color: Styles.theme.darkShade
                                font.pixelSize: Styles.fontSize.pageSection
                            }
                        }

                        CustomRadioButton {
                            id: exactMatch100
                            width: parent.width
                            height: Styles.theme.scaleHeight(55)
                            text: qsTr("100 = Exact Match")
                            checked: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch && Number( gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.matchScale ) === 100

                            onClicked: {
                                if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch) {
                                    currentPageData.gradeMatchOptions.gradeMatch.matchScale = 100
                                    refreshCurrentPageData()
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: Styles.color.tableRowSeparator
                        }

                        CustomRadioButton {
                            id: exactMatch0

                            width: parent.width
                            height: Styles.theme.scaleHeight(55)

                            text: qsTr("0 = Exact Match")

                            checked: gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch && Number(gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch.matchScale ) === 0

                            onClicked: {
                                if (gradeMatchPage.currentPageData && gradeMatchPage.currentPageData.gradeMatchOptions && gradeMatchPage.currentPageData.gradeMatchOptions.gradeMatch) {
                                    currentPageData.gradeMatchOptions.gradeMatch.matchScale = 0
                                    refreshCurrentPageData()
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    ListModel {
        id: gradeLibraryModel
    }

    Popup {
        id: gradeLibrariesPopup

        width: gradeMatchPage.width * 0.95
        height: gradeMatchPage.height * 0.80

        modal: true
        focus: true
        /** @brief Highlighted row of the grade library list. */
        property int selectedRowIndex: -1
        anchors.centerIn: Overlay.overlay

        background: Rectangle {
            color: Styles.color.lightBackground
            radius: Styles.theme.scaleHeight(8)
            border.color: Styles.color.tableRowSeparator
            border.width: 1
        }

        /**
         * @brief Fills the grade library list and marks the selected libraries.
         * @param libraries Array of library names.
         */
        function setLibraries(libraries)
        {
            gradeLibraryModel.clear()

            for (let i = 0; i < libraries.length; i++)
            {
                let libraryName = String(libraries[i]).trim()
                if (libraryName.length === 0)
                    continue

                let isSelected = false
                if (pageData && pageData.gradeMatchOptions && pageData.gradeMatchOptions.gradeLibrary){
                    isSelected = pageData.gradeMatchOptions.gradeLibrary.indexOf( libraryName) >= 0
                }

                gradeLibraryModel.append({
                                             "name": libraryName,
                                             "checked": isSelected
                                         })
            }
        }

        ListView {
            id: gradeLibrariesList

            anchors {
                top: parent.top
                left: parent.left
                right: parent.right
                bottom: gradeLibrariesOkButton.top

                margins: Styles.theme.scaleHeight(8)
                bottomMargin: Styles.theme.scaleHeight(15)
            }

            clip: true

            spacing: 1

            model: gradeLibraryModel

            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
            }

            delegate: Rectangle {
                id: libraryRow
                required property int index
                required property string name
                required property bool checked

                width: gradeLibrariesList.width
                height: Styles.theme.scaleHeight(55)
                color: gradeLibrariesPopup.selectedRowIndex === index ? Styles.color.darkCerulean :Styles.color.lightBackground
                Rectangle {
                    anchors {
                        left: parent.left
                        right: parent.right
                        bottom: parent.bottom
                    }
                    height: 1
                    color: Styles.color.tableRowSeparator
                }

                AppText {
                    anchors {
                        left: parent.left
                        right: checkBoxRect.left
                        leftMargin: Styles.item.leftMargin
                        rightMargin: Styles.theme.scaleHeight(10)
                        verticalCenter: parent.verticalCenter
                    }

                    text: libraryRow.name
                    color: Styles.theme.darkShade
                    font {
                        family: Styles.font.family
                        pixelSize: Styles.fontSize.item
                    }
                }

                Rectangle {
                    id: checkBoxRect
                    anchors {
                        right: parent.right
                        rightMargin: Styles.theme.scaleHeight(18)
                        verticalCenter: parent.verticalCenter
                    }

                    width: Styles.theme.scaleHeight(35)
                    height: Styles.theme.scaleHeight(35)
                    radius: 3
                    color: libraryRow.checked? Styles.color.darkCerulean : Styles.color.lightBackground
                    border.color: Styles.color.darkCerulean
                    border.width: 2

                    AppText {
                        anchors.centerIn: parent
                        text: libraryRow.checked ? "✓" : ""
                        color: Styles.color.textLight
                        font.pixelSize: Styles.theme.scaleHeight(22)
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            gradeLibraryModel.setProperty( libraryRow.index, "checked", !libraryRow.checked )

                            let updatedLibraries = gradeMatchPage.selectedGradeLibraries.slice()
                            let libraryName = libraryRow.name
                            if (libraryRow.checked)
                            {
                                if (updatedLibraries.indexOf(libraryName) === -1)
                                    updatedLibraries.push(libraryName)
                            }
                            else
                            {
                                let removeIndex = updatedLibraries.indexOf(libraryName)
                                if (removeIndex !== -1)
                                    updatedLibraries.splice(removeIndex, 1)
                            }

                            gradeMatchPage.selectedGradeLibraries = updatedLibraries
                        }
                    }
                }
                MouseArea {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: checkBoxRect.x

                    onClicked: {
                        gradeLibrariesPopup.selectedRowIndex = libraryRow.index
                    }
                }
            }
        }

        Rectangle {
            id: gradeLibrariesOkButton

            anchors {
                horizontalCenter: parent.horizontalCenter
                bottom: parent.bottom
            }

            width: Styles.theme.scaleWidth(220)
            height: Styles.theme.scaleHeight(50)
            radius: height / 2
            color: Styles.color.darkCerulean

            AppText {
                anchors.centerIn: parent
                text: qsTr("OK")
                color: Styles.color.textLight
                font.pixelSize: Styles.fontSize.item
            }

            MouseArea {
                anchors.fill: parent
                onClicked: {

                    let selectedLibraries = []
                    for (let i = 0; i < gradeLibraryModel.count; i++)
                    {
                        let item = gradeLibraryModel.get(i)
                        if (item.checked)
                            selectedLibraries.push(item.name)
                    }

                    gradeMatchPage.selectedGradeLibraries = selectedLibraries

                    if (!gradeMatchPage.currentPageData.gradeMatchOptions)
                        currentPageData.gradeMatchOptions = {}

                    currentPageData.gradeMatchOptions.gradeLibrary = selectedLibraries
                    refreshCurrentPageData()
                    gradeLibrariesPopup.close()
                }
            }
        }
    }
    ListModel {
        id: trampLibrariesModel
    }

    Popup {
        id: trampPopup

        width: gradeMatchPage.width * 0.85
        height: gradeMatchPage.height * 0.78

        modal: true
        focus: true

        anchors.centerIn: Overlay.overlay

        /** @brief Index of the selected tramp library. */
        property int selectedIndex: -1

        background: Rectangle {
            color: Styles.color.lightBackground
            radius: Styles.theme.scaleHeight(8)
            border.color: Styles.color.tableRowSeparator
            border.width: 1
        }

        AppText {
            id: trampTitle

            anchors {
                top: parent.top
                left: parent.left
                right: parent.right

                topMargin: Styles.theme.scaleHeight(18)
                leftMargin: Styles.theme.scaleHeight(18)
                rightMargin: Styles.theme.scaleHeight(18)
            }

            text: qsTr("Select Residuals Library")
            color: Styles.theme.darkShade
            font {
                family: Styles.font.family
                pixelSize: Styles.theme.scaleHeight(22)
            }
            wrapMode: Text.WordWrap
        }

        ListView {
            id: trampList

            anchors {
                top: trampTitle.bottom
                left: parent.left
                right: parent.right
                bottom: trampCancel.top

                topMargin: Styles.theme.scaleHeight(12)
                leftMargin: Styles.theme.scaleHeight(8)
                rightMargin: Styles.theme.scaleHeight(8)
                bottomMargin: Styles.theme.scaleHeight(12)
            }

            clip: true

            model: trampLibrariesModel
            spacing: 0
            boundsBehavior: Flickable.StopAtBounds

            delegate: Rectangle {
                id: trampRow
                required property int index
                required property string name

                width: trampList.width
                height: Styles.theme.scaleHeight(65)

                color:
                    trampPopup.selectedIndex === index
                    ? Styles.color.tableHeaderBackground
                    : Styles.color.lightBackground

                Rectangle {
                    anchors {
                        left: parent.left
                        right: parent.right
                        bottom: parent.bottom
                    }

                    height: 1
                    color: Styles.color.tableRowSeparator
                }

                Rectangle {
                    id: radio
                    width: Styles.theme.scaleHeight(28)
                    height: width
                    radius: width / 2

                    anchors {
                        left: parent.left
                        leftMargin: Styles.theme.scaleHeight(18)
                        verticalCenter: parent.verticalCenter
                    }

                    border.width: 2
                    border.color:
                        trampPopup.selectedIndex === trampRow.index ? Styles.color.darkCerulean : Styles.theme.darkShade

                    Rectangle {
                        anchors.centerIn: parent
                        width: Styles.theme.scaleHeight(12)
                        height: width
                        radius: width / 2
                        visible: trampPopup.selectedIndex === trampRow.index
                        color: Styles.color.darkCerulean
                    }
                }

                AppText {
                    anchors {
                        left: radio.right
                        leftMargin: Styles.theme.scaleHeight(25)
                        right: parent.right
                        rightMargin: Styles.theme.scaleHeight(10)
                        verticalCenter: parent.verticalCenter
                    }

                    text:trampRow.name
                    color: Styles.theme.darkShade
                    font {
                        family: Styles.font.family
                        pixelSize: Styles.theme.scaleHeight(18)
                    }
                }

                MouseArea {
                    anchors.fill: parent

                    onClicked: {
                        trampPopup.selectedIndex = trampRow.index
                        gradeMatchPage.selectedTrampLibrary = String(trampRow.name)
                        if (!currentPageData.gradeMatchOptions)
                            currentPageData.gradeMatchOptions = {}

                        currentPageData.gradeMatchOptions.trampLibrary = selectedTrampLibrary
                        refreshCurrentPageData()
                        trampPopup.close()
                    }
                }
            }
        }

        Rectangle {
            id: trampCancel

            anchors {
                horizontalCenter: parent.horizontalCenter
                bottom: parent.bottom
                bottomMargin: Styles.theme.scaleHeight(15)
            }

            width: parent.width * 0.82
            height: Styles.theme.scaleHeight(50)
            radius: height / 2
            color: Styles.color.darkCerulean

            AppText {
                anchors.centerIn: parent
                text: qsTr("Cancel")
                color: Styles.color.textLight
                font {
                    family: Styles.font.family
                    pixelSize: Styles.fontSize.item
                }
            }

            MouseArea {
                anchors.fill: parent

                onClicked: {
                    trampPopup.close()
                }
            }
        }
    }
    ListModel {
        id: gradeCompareModel
    }

    Popup {
        id: gradeComparePopup

        width: parent.width * 0.85
        height: parent.height * 0.70

        modal: true
        focus: true

        anchors.centerIn: Overlay.overlay

        /** @brief Selected grade compare option. */
        property string selectedValue: ""

        background: Rectangle {
            color: Styles.color.lightBackground
            radius: Styles.theme.scaleHeight(8)
            border.color: Styles.color.tableRowSeparator
            border.width: 1
        }

        Column {
            anchors.fill: parent
            anchors.margins: Styles.theme.scaleHeight(8)

            spacing: Styles.theme.scaleHeight(4)

            Rectangle {
                width: parent.width
                height: Styles.theme.scaleHeight(55)

                color: Styles.color.lightBackground

                AppText {
                    anchors.centerIn: parent

                    text: qsTr("Select Grade Compare")

                    color: Styles.theme.darkShade

                    font {
                        family: Styles.font.family
                        pixelSize: Styles.theme.scaleHeight(20)
                    }
                }
            }

            ListView {
                id: gradeCompareList
                width: parent.width
                height: parent.height - gradeCompareOkButton.height - Styles.theme.scaleHeight(65)
                clip: true
                model: gradeCompareModel
                spacing: 0
                boundsBehavior: Flickable.StopAtBounds
                delegate: Rectangle {
                    id: compareRow
                    required property var value

                    width: gradeCompareList.width
                    height: Styles.theme.scaleHeight(55)
                    color: gradeComparePopup.selectedValue === String(value) ? Styles.color.tableHeaderBackground : Styles.color.lightBackground

                    Rectangle {
                        anchors {
                            left: parent.left
                            right: parent.right
                            bottom: parent.bottom
                        }
                        height: 1
                        color: Styles.color.tableRowSeparator
                    }

                    Rectangle {
                        id: compareRadio
                        width: Styles.theme.scaleHeight(28)
                        height: width
                        radius: width / 2
                        anchors {
                            left: parent.left
                            leftMargin: Styles.theme.scaleHeight(18)
                            verticalCenter: parent.verticalCenter
                        }

                        border.width: 2
                        border.color: gradeComparePopup.selectedValue === String(compareRow.value) ? Styles.color.darkCerulean : Styles.theme.darkShade

                        Rectangle {
                            anchors.centerIn: parent
                            width: Styles.theme.scaleHeight(12)
                            height: width
                            radius: width / 2
                            visible: gradeComparePopup.selectedValue === String(compareRow.value)
                            color: Styles.color.darkCerulean
                        }
                    }

                    AppText {
                        anchors {
                            left: compareRadio.right
                            leftMargin: Styles.theme.scaleHeight(25)
                            right: parent.right
                            rightMargin: Styles.theme.scaleHeight(10)
                            verticalCenter: parent.verticalCenter
                        }

                        text: compareRow.value
                        color: Styles.theme.darkShade
                        font {
                            family: Styles.font.family
                            pixelSize: Styles.theme.scaleHeight(18)
                        }
                    }

                    MouseArea {
                        anchors.fill: parent

                        onClicked: {
                            let selectedValue = String(compareRow.value)

                            if (!gradeMatchPage.currentPageData.gradeMatchOptions)
                                currentPageData.gradeMatchOptions = {}

                            if (!currentPageData.gradeMatchOptions.gradeCompare)
                                currentPageData.gradeMatchOptions.gradeCompare = {}

                            currentPageData.gradeMatchOptions.gradeCompare.selected = selectedValue
                            refreshCurrentPageData()
                            gradeComparePopup.close()
                        }
                    }
                }
            }
            Rectangle {
                id: gradeCompareOkButton
                width: Styles.theme.scaleWidth(220)
                height: Styles.theme.scaleHeight(50)
                anchors.horizontalCenter: parent.horizontalCenter
                radius: height / 2
                color: Styles.color.darkCerulean
                AppText {
                    anchors.centerIn: parent
                    text: qsTr("OK")
                    color: Styles.color.textLight
                    font {
                        family: Styles.font.family
                        pixelSize: Styles.fontSize.item
                    }
                }

                MouseArea {
                    anchors.fill: parent

                    onClicked: {
                        gradeComparePopup.close()
                    }
                }
            }
        }
    }

    ListModel {
        id: gradeBaseModel
    }

    Popup {
        id: passFailPopup
        width: parent.width * 0.95
        height: parent.height * 0.85
        modal: true
        focus: true
        anchors.centerIn: Overlay.overlay
        /** @brief Base material whose grades are listed. */
        property string selectedBase: ""
        /** @brief Grades by base material as received from the device. */
        property var gradeListData: ({})

        background: Rectangle {
            color: Styles.color.lightBackground
            radius: 8
            border.color: Styles.color.tableRowSeparator
            border.width: 1
        }

        /** @brief Fills the base material list from the grades grouped by base. */
        function loadGradeBases()
        {
            gradeBaseModel.clear()
            let gradeData = AppInterface.settings.gradeListByBase
            if (!gradeData) {
                console.log("PASS FAIL: gradeListByBase is empty")
                return
            }

            let baseList = Object.keys(gradeData)
            for (let i = 0; i < baseList.length; ++i) {
                let baseName = String(baseList[i]).trim()
                if (baseName === "")
                    continue
                gradeBaseModel.append({
                                          "baseName": baseName,
                                          "sourceKey": baseList[i]
                                      })
            }
        }
        onOpened:
        {
            selectedBase = ""
        }

        Column {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 8
            ListView {
                id: gradeBaseList
                width: parent.width
                height: parent.height -cancelBaseButton.height -parent.spacing
                clip: true
                spacing: 3

                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }

                model: gradeBaseModel

                delegate: Rectangle {
                    id: baseRow
                    required property string baseName
                    required property var sourceKey

                    width: gradeBaseList.width
                    height: Styles.theme.scaleHeight(55)
                    color: Styles.color.darkCerulean
                    radius: 2
                    AppText {
                        anchors.left: parent.left
                        anchors.leftMargin: Styles.item.leftMargin
                        anchors.verticalCenter: parent.verticalCenter
                        text: baseRow.baseName
                        color: Styles.color.textLight
                        font {
                            family: Styles.font.family
                            pixelSize: Styles.fontSize.item
                        }
                    }

                    AppText {
                        anchors.right: parent.right
                        anchors.rightMargin: Styles.item.leftMargin
                        anchors.verticalCenter: parent.verticalCenter
                        text: ">"
                        color: Styles.color.textLight
                        font {
                            family: Styles.font.family
                            pixelSize: Styles.theme.scaleHeight(25)
                        }
                    }
                    MouseArea {
                        anchors.fill: parent

                        onClicked: {
                            passFailPopup.selectedBase = String(baseRow.sourceKey)
                            gradeNamePopup.open()
                        }
                    }
                }
            }

            Rectangle {

                id: cancelBaseButton
                width: Styles.theme.scaleWidth(220)
                height: Styles.theme.scaleHeight(45)
                anchors.horizontalCenter: parent.horizontalCenter
                radius: height / 2
                color: Styles.color.darkCerulean
                AppText {
                    anchors.centerIn: parent
                    text: qsTr("Cancel")
                    color: Styles.color.textLight
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked:
                    {
                        passFailPopup.close()
                    }
                }
            }
        }
    }

    ListModel {
        id: gradeNameModel
    }

    Popup {
        id: gradeNamePopup
        width: parent.width * 0.95
        height: parent.height * 0.85
        modal: true
        focus: true
        anchors.centerIn: Overlay.overlay
        background: Rectangle {
            color: Styles.color.lightBackground
            radius: 8
            border.color: Styles.color.tableRowSeparator
            border.width: 1
        }

        /** @brief Fills the grade list for the selected base material. */
        function loadGrades()
        {
            gradeNameModel.clear()
            if(!passFailPopup.selectedBase || !AppInterface.settings.gradeListByBase)
                return
            let grades =AppInterface.settings.gradeListByBase[passFailPopup.selectedBase ]
            if(!grades)
                return
            for(let i = 0; i < grades.length; i++)
            {
                gradeNameModel.append({"gradeName":String(grades[i])})
            }
        }

        onOpened:
        {
            loadGrades()
        }

        Column {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 8
            ListView {

                id: gradeNameList
                width: parent.width
                height:parent.height -cancelGradeButton.height -parent.spacing
                clip: true
                spacing: 3
                boundsBehavior:Flickable.StopAtBounds

                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }

                model: gradeNameModel
                delegate: Rectangle {
                    id: gradeNameRow
                    required property string gradeName

                    width: gradeNameList.width
                    height:Styles.theme.scaleHeight(55)
                    color:Styles.color.darkCerulean
                    radius: 2
                    AppText {
                        anchors.left: parent.left
                        anchors.leftMargin: Styles.item.leftMargin
                        anchors.verticalCenter: parent.verticalCenter
                        text: gradeNameRow.gradeName
                        color:Styles.color.textLight

                        font {
                            family:Styles.font.family
                            pixelSize: Styles.fontSize.item
                        }
                    }

                    AppText {
                        anchors.right: parent.right
                        anchors.rightMargin:20
                        anchors.verticalCenter:parent.verticalCenter
                        text: ">"
                        color:Styles.color.textLight
                        font.pixelSize:Styles.theme.scaleHeight(25)
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked:
                        {
                            let selectedGrade =String(gradeNameRow.gradeName)
                            if (!gradeMatchPage.currentPageData.gradeMatchOptions)
                                currentPageData.gradeMatchOptions = {}

                            if (!currentPageData.gradeMatchOptions.passFail)
                                currentPageData.gradeMatchOptions.passFail = {}

                            currentPageData.gradeMatchOptions.passFail.grade = selectedGrade
                            refreshCurrentPageData()
                            gradeNamePopup.close()
                            passFailPopup.close()
                        }
                    }
                }
            }

            Rectangle {
                id: cancelGradeButton
                width:Styles.theme.scaleWidth(220)
                height:Styles.theme.scaleHeight(45)
                anchors.horizontalCenter:parent.horizontalCenter
                radius:height / 2
                color:Styles.color.darkCerulean
                AppText {
                    anchors.centerIn: parent
                    text:qsTr("Cancel")
                    color:Styles.color.textLight
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked:
                    {
                        gradeNamePopup.close()
                    }
                }
            }
        }
    }


    /** @brief Fills the grade compare option list. */
    function loadGradeCompare()
    {
        gradeCompareModel.clear()
        for (let i = 0; i < gradeCompareArray.length; i++) {
            gradeCompareModel.append({ "value": gradeCompareArray[i]})
        }
    }

    /** @brief Copies the received grade match settings into currentPageData and initialises the controls. */
    function loadPageData()
    {
        let data = gradeMatchPage.pageData
        if (!data || !data.gradeMatchOptions)
            return

        currentPageData = JSON.parse(JSON.stringify(data))
        let options = currentPageData.gradeMatchOptions

        if (!options.gradeMatch)
            options.gradeMatch = {}

        if (!options.gradeMatch.matchParams)
            options.gradeMatch.matchParams = {}

        if (!options.passFail)
            options.passFail = {}

        if (!options.passFail.matchParams)
            options.passFail.matchParams = {}

        if (!options.gradeCompare)
            options.gradeCompare = {}

        if (!options.gradeLibrary)
            options.gradeLibrary = []

        if (options.trampLibrary === undefined || options.trampLibrary === null)
            options.trampLibrary = ""

        selectedGradeLibraries = options.gradeLibrary.slice()
        selectedTrampLibrary = String(options.trampLibrary)

    }


}
