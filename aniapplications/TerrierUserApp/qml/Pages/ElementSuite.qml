/**
 * @file      qml/Pages/ElementSuite.qml
 * @brief     Shows the elements of interest analysed by each beam.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import Terrier

SettingsPage {
    id: elementSuite

    pageData: AppInterface.settings.regionsOfInterest

    ListModel {
        id: beamModel
    }

    Connections {
        target: AppInterface.settings

        function onRegionsOfInterestChanged() {
            elementSuite.updateData()
        }
    }

    Column {
        anchors.fill: parent

        Header {
            id: header
            width: parent.width
            title: qsTr("Element Suite")
            titleIcon: Styles.icons.target
            backgroundColor: Styles.color.white
            textColor: Styles.color.pureBlack
            onBackClicked: {
                elementSuite.saveChanges()
                AppShell.pageManager.popAction()
            }
            onCloseClicked: {
                elementSuite.saveChanges()
                AppShell.pageManager.popAction()
            }
        }


        Rectangle {
            width: parent.width
            height: parent.height - Styles.theme.scaleHeight(44)
            color: "transparent"

            Column {
                id: colContent

                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                }

                width: parent.width
                spacing: 0

                Repeater {
                    id: beamRepeater

                    model: beamModel

                    delegate: Column {
                        id: beamDelegate
                        required property int index
                        required property string voltage
                        required property string elementList

                        width: parent.width
                        spacing: 0

                        Rectangle {
                            width: parent.width
                            height: Styles.theme.scaleHeight(22)
                            color: Styles.color.tableHeaderBackground

                            AppText {
                                anchors {
                                    left: parent.left
                                    leftMargin: Styles.item.leftMargin
                                    verticalCenter: parent.verticalCenter
                                }

                                text: qsTr("Beam ") +(beamDelegate.index + 1) +":  " +beamDelegate.voltage +" kV"

                                font.pixelSize: Styles.theme.scaleHeight(18)
                            }
                        }

                        AppText {
                            width: parent.width

                            leftPadding: Styles.item.leftMargin
                            rightPadding: Styles.item.leftMargin
                            topPadding: Styles.theme.scaleHeight(8)
                            bottomPadding: Styles.theme.scaleHeight(8)

                            wrapMode: Text.WordWrap
                            fontSizeMode: Text.FixedSize

                            text: beamDelegate.elementList
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: Styles.color.tableRowSeparator
                        }
                    }
                }
            }
        }
    }


    /** @brief Rebuilds the per-beam element list from the regions of interest. */
    function updateData() {
        beamModel.clear()

        let roiData = AppInterface.settings.regionsOfInterest

        if (!roiData || !roiData.beams)
            return

        let beamArr = roiData.beams.beamArr

        if (!beamArr)
            return

        for (let i = 0; i < beamArr.length; i++) {

            let beam = beamArr[i]
            let roi = beam.regionsOfInterest || []
            let priority = beam.priorityElement || []
            let elementList = ""

            for (let j = 0; j < roi.length; j++) {

                let element = roi[j]

                if (priority.indexOf(element) >= 0) {
                    elementList +="<font color='red'>" +element + "</font>"
                } else {
                    elementList += element
                }

                if (j < roi.length - 1)
                    elementList += ", "
            }

            beamModel.append({
                "voltage": beam.voltage || "",
                "elementList": elementList
            })
        }
    }

    Component.onCompleted: {
        updateData()
    }

}
