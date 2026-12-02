/**
 * @file      qml/Pages/NewChemistryTable.qml
 * @brief     Alternative sortable chemistry results table for a selected test analysis.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import Terrier


Item {
    id: root

    /** @brief Chemistry rows of the result (array of element maps). */
    property var tableModel
    /** @brief Chemistry table view-model used for sorting. */
    property var chemistryTableRef
    /** @brief Sub-header text of the result. */
    property var subHeaderText




    width: parent ? parent.width : 480
    height: parent ? parent.height : 600

    Column {
        anchors.fill: parent
        spacing: 0

        Rectangle{
            width: parent.width
            height: 7
            gradient: Gradient {
                orientation: Gradient.Horizontal

                GradientStop { position: 0.0; color: Styles.color.midnightBlue  }   // darkest
                GradientStop { position: 0.5; color: Styles.color.cobaltBlue }   // medium
                GradientStop { position: 1.0; color: Styles.color.midnightBlue  }   // darkest
            }
        }
        // =======================
        // SORT BUTTON ROW
        // =======================
        Row {
            id: sortRow
            height: 50
            width: parent.width
            spacing: 5

            // ---------- EL ----------
            Rectangle {
                width: parent.width * 0.20
                height: 50
                color: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ElementNameRole ? Styles.color.darkCerulean  : Styles.color.lightBlue

                Text {
                    id:textid1
                    anchors.centerIn: parent
                    text: "El"
                    color: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ElementNameRole ? Styles.color.lightBackground  : Styles.color.pureBlack
                    font.bold: true
                    font.pixelSize: 20
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        root.chemistryTableRef.sortTable(AnalysisManager.ElementNameRole)
                        console.info("777777777777777777",root.chemistryTableRef.lastSortedColumn)
                    }
                }

                Rectangle{
                    id:rectlineid1
                    width: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ElementNameRole ? parent.width - 25 : parent.width
                    height: 3
                    anchors.top: textid1.bottom
                    anchors.topMargin: 10
                    color: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ElementNameRole ? Styles.color.midnightBlue  : Styles.color.steelBlue
                }
                Rectangle{
                    width: 25
                    height:20
                    anchors.left: rectlineid1.right
                    anchors.top: textid1.bottom
                    color:Styles.color.transparent
                    visible: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ElementNameRole
                    Text{
                        text: root.chemistryTableRef.currentOrder === Qt.AscendingOrder ? "" : ""
                        font{pixelSize: 20;family: Styles.font.awesome_6_pro_regular}
                        width:40
                        height: 40
                        color: Styles.color.lightBackground
                    }

                }
            }

            // ---------- % ----------
            Rectangle {
                width: parent.width * 0.26
                height: 50
                color: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ConcentrationRole ? Styles.color.darkCerulean  : Styles.color.lightBlue

                Text {
                    id:textid2
                    anchors.centerIn: parent
                    text: "%"
                    color: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ConcentrationRole ? Styles.color.lightBackground  : Styles.color.pureBlack
                    font.bold: true
                    font.pixelSize: 20
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        root.chemistryTableRef.sortTable(AnalysisManager.ConcentrationRole)
                        console.info("777777777777777777",root.chemistryTableRef.lastSortedColumn)
                    }
                }

                Rectangle{
                    id:rectlineid2
                    width: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ConcentrationRole ? parent.width - 25 : parent.width
                    height: 3
                    anchors.top: textid2.bottom
                    anchors.topMargin: 10
                    color: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ConcentrationRole ? Styles.color.midnightBlue  : Styles.color.steelBlue
                }
                Rectangle{
                    width: 25
                    height:20
                    anchors.left: rectlineid2.right
                    anchors.top: textid2.bottom
                    color:Styles.color.transparent
                    visible: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ConcentrationRole
                    Text{
                        text: root.chemistryTableRef.currentOrder === Qt.AscendingOrder ? "" : ""
                        font{pixelSize: 20;family: Styles.font.awesome_6_pro_regular}
                        width:40
                        height: 40
                        color: Styles.color.lightBackground
                    }
                }

            }

            // ---------- +/-3a ----------
            Rectangle {
                width: parent.width * 0.24
                height: 50
                color: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ErrorRole ? Styles.color.darkCerulean  : Styles.color.lightBlue

                Text {
                    id:textid3
                    anchors.centerIn: parent
                    text: "+/-3a"
                    color: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ErrorRole ? Styles.color.lightBackground  : Styles.color.pureBlack
                    font.bold: true
                    font.pixelSize: 20
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        root.chemistryTableRef.sortTable(AnalysisManager.ErrorRole)
                    }
                }


                Rectangle{
                    id:rectlineid3
                    width: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ErrorRole ? parent.width - 25 : parent.width
                    height: 3
                    anchors.top: textid3.bottom
                    anchors.topMargin: 10
                    color: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ErrorRole ? Styles.color.midnightBlue  : Styles.color.steelBlue
                }
                Rectangle{
                    width: 25
                    height:20
                    anchors.left: rectlineid3.right
                    anchors.top: textid3.bottom
                    color:Styles.color.transparent
                    visible: root.chemistryTableRef.lastSortedColumn === AnalysisManager.ErrorRole
                    Text{
                        text: root.chemistryTableRef.currentOrder === Qt.AscendingOrder ? "" : ""
                        font{pixelSize: 20;family: Styles.font.awesome_6_pro_regular}
                        width:40
                        height: 40
                        color: Styles.color.lightBackground
                    }
                }

            }

            // ---------- 430 ----------
            Rectangle {
                width: parent.width * 0.34
                height: 50
                color:Styles.color.lightBlue

                Text {
                    id:textid4
                    anchors.centerIn: parent
                    text: root.subHeaderText
                    color:Styles.color.pureBlack
                    font.bold: true
                    font.pixelSize: 20
                }

                Rectangle{
                    width: parent.width
                    height: 3
                    anchors.top: textid4.bottom
                    anchors.topMargin: 10
                    color:Styles.color.steelBlue
                }
            }
        }


        // =======================
        // TABLE LISTVIEW
        // =======================
        Rectangle {
            width: parent.width
            height: parent.height - sortRow.height
            clip: true

            ListView {
                width: parent.width
                height: parent.height
                model: root.tableModel
                spacing: 5
                clip: true

                delegate: Rectangle {
                    id: chemistryRow
                    required property var modelData

                    width: ListView.view.width
                    height: 60

                    Row {
                        anchors.fill: parent
                        spacing: 2

                        Rectangle {
                            width: parent.width * 0.20
                            height: parent.height

                            Text {
                                anchors.centerIn: parent
                                text: chemistryRow.modelData.elementName
                                font.pixelSize: 20
                            }
                        }

                        Rectangle {
                            width: parent.width * 0.26
                            height: parent.height
                            Text {
                                anchors.centerIn: parent
                                text: chemistryRow.modelData.concentration
                                font.pixelSize: 20
                            }
                        }

                        Rectangle {
                            width: parent.width * 0.26
                            height: parent.height
                            Text {
                                anchors.centerIn: parent
                                text: chemistryRow.modelData.error
                                font.pixelSize: 20
                            }
                        }

                        Rectangle {
                            width: parent.width * 0.28
                            height: parent.height
                            color: Styles.color.transparent

                            GradeSpec {
                                anchors.top:parent.top
                                width: parent.width +12
                                height: 15
                                strData: chemistryRow.modelData.gradeSpec
                            }

                        }
                    }


                    Rectangle {
                        height: 1
                        width: parent.width
                        anchors.bottom: parent.bottom
                        color: Styles.color.pureBlack
                    }
                }
            }
        }
    }

}
