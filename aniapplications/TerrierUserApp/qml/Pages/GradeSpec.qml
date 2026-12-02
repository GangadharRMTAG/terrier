/**
 * @file      qml/Pages/GradeSpec.qml
 * @brief     Displays an element grade specification and its acceptable range.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import Terrier

Rectangle {
    id: gradeSpec
    color: Styles.color.transparent

    /** @brief Comma-separated grade spec string from the backend (text, limits, arrow position, bar segments). */
    property string strData: ""
    /** @brief strData split into its fields. */
    property var splitStringData: strData.split(',')
    /** @c true if strData contains a grade specification. */
    property bool isGradeSpec: splitStringData[1] !== undefined
    /** @brief Colour of the value texts. */
    property string textColor: ""

    /** @brief Measured value text. */
    property string text1: isGradeSpec ? splitStringData[0] : ""
    /** @brief Lower limit text. */
    property string text2: isGradeSpec ? splitStringData[1] : ""
    /** @brief Upper limit text. */
    property string text3: isGradeSpec ? splitStringData[2] : ""
    /** @brief X position of the measured-value arrow on the bar. */
    property real arrowValue: isGradeSpec ? (dataPlot.width * parseFloat(splitStringData[3])) - 1 : 0.0
    /** @brief Width fraction of the first (red) bar segment. */
    property real value1: parseGradeSpecValue(4)
    /** @brief Width fraction of the second (yellow) bar segment. */
    property real value2: parseGradeSpecValue(5)
    /** @brief Width fraction of the middle (green) bar segment. */
    property real value3: isGradeSpec ? 1.0 - (parseFloat(splitStringData[4]) + parseFloat(splitStringData[5]) +
        parseFloat(splitStringData[6]) + parseFloat(splitStringData[7])) : 0.0
    /** @brief Width fraction of the fourth (yellow) bar segment. */
    property real value4: parseGradeSpecValue(6)
    /** @brief Width fraction of the last (red) bar segment. */
    property real value5: parseGradeSpecValue(7)

    /**
     * @brief Reads a bar segment fraction from strData.
     * @param index Field index in splitStringData.
     * @return Parsed fraction; 0 and missing values become 0.001 so segments stay visible.
     */
    function parseGradeSpecValue(index) {
        if (isGradeSpec) {
            let value = parseFloat(splitStringData[index])
            if (value === 0.0)
                return 0.001
            else return value
        } else {
            return 0.001
        }
    }


    Rectangle {
        id: dataPlot
        visible: gradeSpec.isGradeSpec
        color: Styles.color.transparent
        width: Styles.theme.scaleWidth(108)
        height: Styles.theme.scaleHeight(6)
        /** @brief Gap between bar segments. */
        readonly property real gap: Styles.theme.scaleWidth(2)
        /** @brief X where the first red segment ends. */
        readonly property real redEndX: dataPlot.width * gradeSpec.value1
        /** @brief X where the first yellow segment ends. */
        readonly property real yellowEndX: dataPlot.width * (gradeSpec.value1 + gradeSpec.value2)
        /** @brief X where the green segment ends. */
        readonly property real greenEndX: dataPlot.width * (gradeSpec.value1 + gradeSpec.value2 + gradeSpec.value3)
        /** @brief X where the second yellow segment ends. */
        readonly property real endYellowEndX: dataPlot.width * (gradeSpec.value1 + gradeSpec.value2 + gradeSpec.value3 + gradeSpec.value4)

        Rectangle {
            id: redSegment
            x: 0
            width: Math.max(0, dataPlot.redEndX - dataPlot.gap / 2)
            height: dataPlot.height
            radius: height / 2
            color: Styles.color.redbar
            clip: true
        }

        Rectangle {
            id: startYellowSegment
            x: dataPlot.redEndX + dataPlot.gap / 2
            width: Math.max( 0, dataPlot.yellowEndX - dataPlot.redEndX - dataPlot.gap)
            height: dataPlot.height
            radius: height / 2
            color: Styles.color.orangebar
        }
        Rectangle {
            x: dataPlot.yellowEndX + dataPlot.gap / 2
            width: Math.max(1, dataPlot.greenEndX - dataPlot.yellowEndX - dataPlot.gap)
            height: dataPlot.height
            radius: height / 2
            color: Styles.color.greenbar
        }

        Rectangle {
            x: dataPlot.greenEndX + dataPlot.gap / 2
            width: Math.max(1, dataPlot.endYellowEndX - dataPlot.greenEndX - dataPlot.gap)
            height: dataPlot.height
            radius: height / 2
            color: Styles.color.orangebar
        }

        Rectangle {
            x: dataPlot.endYellowEndX + dataPlot.gap / 2
            width: Math.max(1, dataPlot.width - dataPlot.endYellowEndX - dataPlot.gap / 2)
            height: dataPlot.height
            radius: height / 2
            color: Styles.color.redbar
        }

        anchors {
            top: parent.top
            horizontalCenter: parent.horizontalCenter
            topMargin: 9
        }

        Rectangle {
            id: indicatorGap
            width: arrow.width + 4
            height: dataPlot.height
            color: Styles.theme.cardBackground
            x: arrow.x - 2
            anchors.verticalCenter: dataPlot.verticalCenter
            z: 1
        }


        Rectangle {
            id: arrow
            z: 2
            width: 4
            height: 18
            radius: width / 2
            color: Styles.color.checkBoxBlack
            anchors.verticalCenter: dataPlot.verticalCenter
            x: Math.max( 0, Math.min( dataPlot.width - width, gradeSpec.arrowValue - width / 2 ) )
            Behavior on x {
                NumberAnimation {
                    easing.type: Easing.OutQuint
                    duration: 800
                }
            }
        }

    }

    Item {
        id: valueRow
        visible: gradeSpec.isGradeSpec
        anchors {
            top: dataPlot.bottom
            left: dataPlot.left
            right: dataPlot.right
            topMargin: 2
        }

        width: dataPlot.width
        height : 16

        AppText {
            id: minVal
            text: gradeSpec.text2
            width: valueRow.width/ 2
            height:16
            anchors { left: parent.left; top: parent.top }
            font.pixelSize: Styles.fontSize.subItem
            color: Styles.color.barvalue
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignVCenter
        }

        AppText {
            id: maxVal
            text: gradeSpec.text3
            font.pixelSize: Styles.fontSize.subItem
            color: Styles.color.barvalue
            width: valueRow.width / 2
            height: Styles.theme.scaleHeight(16)
            anchors { top: valueRow.top; right: valueRow.right }
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignVCenter
        }
    }
    AppText {
        id: gradeText
        visible : !gradeSpec.isGradeSpec
        anchors.fill: parent
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: Styles.fontSize.item
        font.bold: true
        text: gradeSpec.strData
        color: !gradeSpec.isGradeSpec ? gradeSpec.textColor : minVal.color
    }
}
