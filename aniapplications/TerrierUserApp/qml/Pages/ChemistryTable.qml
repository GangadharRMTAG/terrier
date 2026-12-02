/**
 * @file      qml/Pages/ChemistryTable.qml
 * @brief     Sortable chemistry results table for a selected test analysis.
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
    /** @brief Chemistry table view-model used for sorting (AppInterface.chemistryTable). */
    property var chemistryTableRef
    /** @brief Sub-header text of the result. */
    property var subHeaderText
    Rectangle {
           anchors.fill: parent
           color: Styles.theme.cardBackground
       }

    width: parent ? parent.width : Styles.theme.scaleWidth(480)
    height: parent ? parent.height : Styles.theme.scaleHeight(600)

    Column {
        anchors.fill: parent
        spacing: 0

        Rectangle{
            width: parent.width
            height: Styles.theme.scaleHeight(8)
            color: Styles.theme.cardBackground
        }

        // =======================
        // SORT BUTTON ROW
        // =======================
        Rectangle {
            id: headerBackground

            width: Styles.theme.scaleWidth(270)
            height: Styles.theme.scaleHeight(34)
            radius: Styles.theme.scaleWidth(4)
            color: Styles.theme.tableHeader
            anchors.horizontalCenter: parent.horizontalCenter
            clip: true

            Row {
                id: sortRow

                anchors.fill: parent
                spacing: 0

                // ---------- ELEMENT ----------
                Rectangle {
                    width: Styles.theme.scaleWidth(44)
                    height: parent.height
                    color: Styles.color.transparent

                    Row {
                        anchors.centerIn: parent
                        spacing: Styles.theme.scaleWidth(3)

                        AppText {
                            anchors.verticalCenter: parent.verticalCenter

                            text: "EL"

                            color: root.chemistryTableRef
                                   && root.chemistryTableRef.lastSortedColumn
                                      === AnalysisManager.ElementNameRole
                                   ? Styles.theme.tableHeaderActive
                                   : Styles.theme.tableTextColor

                            font.bold: true
                            font.pixelSize: Styles.fontSize.subItem
                            verticalAlignment: Text.AlignVCenter
                        }

                        Item {
                            width: Styles.theme.scaleWidth(10)
                            height: Styles.theme.scaleHeight(22)

                            anchors.verticalCenter: parent.verticalCenter

                            Column {
                                anchors.centerIn: parent
                                spacing: -10

                                AppText {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: Styles.icons.up

                                    color: root.chemistryTableRef
                                           && root.chemistryTableRef.lastSortedColumn
                                              === AnalysisManager.ElementNameRole
                                           && root.chemistryTableRef.currentOrder
                                              === Qt.AscendingOrder
                                           ? Styles.theme.tableHeaderActive
                                           : Styles.theme.tableTextColor

                                    font.pixelSize: Styles.fontSize.subItem
                                }

                                AppText {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: Styles.icons.down

                                    color: root.chemistryTableRef
                                           && root.chemistryTableRef.lastSortedColumn
                                              === AnalysisManager.ElementNameRole
                                           && root.chemistryTableRef.currentOrder
                                              === Qt.DescendingOrder
                                           ? Styles.theme.tableHeaderActive
                                           : Styles.theme.tableTextColor

                                    font.pixelSize: Styles.fontSize.subItem
                                }
                            }
                        }
                    }

                    Rectangle {
                        width: 2
                        height: parent.height - Styles.theme.scaleHeight(8)
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        color: Styles.theme.tableBorder
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor

                        onClicked: {
                            if (root.chemistryTableRef) {
                                root.chemistryTableRef.sortTable(
                                    AnalysisManager.ElementNameRole)
                            }
                        }
                    }
                }

                // ---------- CONCENTRATION ----------
                Rectangle {
                    width: Styles.theme.scaleWidth(60)
                    height: parent.height
                    color: Styles.color.transparent

                    Row {
                        anchors.centerIn: parent
                        spacing: Styles.theme.scaleWidth(7)

                        AppText {
                            anchors.verticalCenter: parent.verticalCenter

                            text: "%"

                            color: root.chemistryTableRef
                                   && root.chemistryTableRef.lastSortedColumn
                                      === AnalysisManager.ConcentrationRole
                                   ? Styles.theme.tableHeaderActive
                                   : Styles.theme.tableTextColor

                            font.bold: true
                            font.pixelSize: Styles.fontSize.subItem
                            verticalAlignment: Text.AlignVCenter
                        }

                        Item {
                            width: Styles.theme.scaleWidth(10)
                            height: Styles.theme.scaleHeight(22)

                            anchors.verticalCenter: parent.verticalCenter

                            Column {
                                anchors.centerIn: parent
                                spacing: -10

                                AppText {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: Styles.icons.up

                                    color: root.chemistryTableRef
                                           && root.chemistryTableRef.lastSortedColumn
                                              === AnalysisManager.ConcentrationRole
                                           && root.chemistryTableRef.currentOrder
                                              === Qt.AscendingOrder
                                           ? Styles.theme.tableHeaderActive
                                           : Styles.theme.tableTextColor

                                    font.pixelSize: Styles.fontSize.subItem
                                }

                                AppText {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: Styles.icons.down

                                    color: root.chemistryTableRef
                                           && root.chemistryTableRef.lastSortedColumn
                                              === AnalysisManager.ConcentrationRole
                                           && root.chemistryTableRef.currentOrder
                                              === Qt.DescendingOrder
                                           ? Styles.theme.tableHeaderActive
                                           : Styles.theme.tableTextColor

                                    font.pixelSize: Styles.fontSize.subItem
                                }
                            }
                        }
                    }

                    Rectangle {
                        width: 2
                        height: parent.height - Styles.theme.scaleHeight(8)
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        color: Styles.theme.tableBorder
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor

                        onClicked: {
                            if (root.chemistryTableRef) {
                                root.chemistryTableRef.sortTable(
                                    AnalysisManager.ConcentrationRole)
                            }
                        }
                    }
                }

                // ---------- ERROR ----------
                Rectangle {
                    width: Styles.theme.scaleWidth(56)
                    height: parent.height
                    color: Styles.color.transparent

                    AppText {
                        anchors.fill: parent

                        text: "+/- 3σ"

                        color: root.chemistryTableRef
                               && root.chemistryTableRef.lastSortedColumn
                                  === AnalysisManager.ErrorRole
                               ? Styles.theme.tableHeaderActive
                               : Styles.theme.tableTextColor

                        font.bold: true
                        font.pixelSize: Styles.fontSize.subItem
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                        wrapMode: Text.NoWrap
                    }

                    Rectangle {
                        width: 2
                        height: parent.height - Styles.theme.scaleHeight(8)
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        color: Styles.theme.tableBorder
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor

                        onClicked: {
                            if (root.chemistryTableRef) {
                                root.chemistryTableRef.sortTable(
                                    AnalysisManager.ErrorRole)
                            }
                        }
                    }
                }

                // ---------- GRADE ----------
                Rectangle {
                    width: Styles.theme.scaleWidth(110)
                    height: parent.height
                    color: Styles.color.transparent

                    AppText {
                        anchors.fill: parent

                        text: root.subHeaderText || ""

                        color: Styles.theme.tableTextColor
                        font.bold: true
                        font.pixelSize: Styles.fontSize.subItem
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                        wrapMode: Text.NoWrap
                    }
                }
            }
        }

        // Space between the header and results.
        Rectangle {
            width: parent.width
            height: Styles.theme.scaleHeight(12)
            color: Styles.theme.cardBackground
        }

        // =======================
        // TABLE LISTVIEW
        // =======================
        Rectangle {
            id: tableArea

            width: Styles.theme.scaleWidth(270)

            height: Math.max(
                        0,
                        parent.height
                        - Styles.theme.scaleHeight(8)
                        - headerBackground.height
                        - Styles.theme.scaleHeight(12))

            anchors.horizontalCenter: parent.horizontalCenter
            clip: true
            color: Styles.theme.cardBackground

            ListView {
                id: tableList

                anchors.fill: parent
                model: root.tableModel
                clip: true
                spacing: 0
                boundsBehavior: Flickable.StopAtBounds

                delegate: Rectangle {
                    id: resultRow

                    required property var modelData
                    required property int index


                    width: tableList.width
                    height: Styles.theme.scaleHeight(40)
                    color: Styles.theme.cardBackground

                    Row {
                        anchors.fill: parent
                        spacing: 0

                        // ---------- ELEMENT ----------
                        Rectangle {
                            width: Styles.theme.scaleWidth(44)
                            height: parent.height
                            color: Styles.color.transparent

                            Rectangle {
                                anchors.centerIn: parent

                                width: Math.max(
                                           0,
                                           Math.min(
                                               parent.width
                                               - Styles.theme.scaleWidth(4),
                                               Styles.theme.scaleWidth(30)))

                                height: Styles.theme.scaleHeight(24)
                                radius: Styles.theme.scaleWidth(4)
                                color: Styles.theme.tableHeader

                                AppText {
                                    anchors.centerIn: parent

                                    text: resultRow.modelData
                                          ? (resultRow.modelData.elementName || "")
                                          : ""

                                    color: Styles.color.textColorDarkMode
                                    font.pixelSize: Styles.fontSize.subItem
                                    font.bold: true
                                }
                            }
                        }

                        // ---------- CONCENTRATION ----------
                        Rectangle {
                            width: Styles.theme.scaleWidth(60)
                            height: parent.height
                            color: Styles.color.transparent

                            AppText {
                                anchors.fill: parent

                                text: {
                                    if (!resultRow.modelData
                                            || resultRow.modelData.concentration === undefined
                                            || modelData.concentration === null) {
                                        return ""
                                    }

                                    let value =
                                        String(modelData.concentration).trim()

                                    if (value === "")
                                        return ""

                                    // Remove any existing percentage symbol.
                                    return value.replace(/%/g, "").trim()
                                }

                                color: Styles.color.textColorDarkMode
                                font.pixelSize: Styles.fontSize.subItem
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                                wrapMode: Text.NoWrap
                            }
                        }

                        // ---------- ERROR ----------
                        Rectangle {
                            width: Styles.theme.scaleWidth(56)
                            height: parent.height
                            color: Styles.color.transparent

                            AppText {
                                anchors.fill: parent

                                text: resultRow.modelData
                                      && resultRow.modelData.error !== undefined
                                      && modelData.error !== null
                                      ? String(modelData.error).trim()
                                      : ""

                                color: Styles.color.textColorDarkMode
                                font.pixelSize: Styles.fontSize.subItem
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                                wrapMode: Text.NoWrap
                            }
                        }

                        // ---------- GRADE SPEC ----------
                        Rectangle {
                            width: Styles.theme.scaleWidth(110)
                            height: parent.height
                            color: Styles.color.transparent

                            GradeSpec {
                                anchors.centerIn: parent

                                width: Math.max(
                                           0,
                                           Math.min(
                                               Styles.theme.scaleWidth(100),
                                               parent.width
                                               - Styles.theme.scaleWidth(4)))

                                height: Math.min(
                                            Styles.theme.scaleHeight(32),
                                            parent.height)

                                strData: resultRow.modelData
                                         ? (resultRow.modelData.gradeSpec || "")
                                         : ""
                            }
                        }
                    }

                    // Row separator.
                    Rectangle {
                        height: 1
                        width: parent.width
                        anchors.bottom: parent.bottom
                        color: Styles.theme.tableBorder
                    }
                }
            }
        }
    }
}
