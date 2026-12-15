/**
 * @file      qml/Pages/SpectrumChart.qml
 * @brief     Chart of the spectrum samples for the current test result.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtCharts
import QtQuick.Controls.Fusion
import Terrier

Rectangle {
    id: spectrumChart

    anchors.fill: parent

    /** @brief Spectrum channel counts to plot. */
    property var graphData: []
    /** @brief Emitted when the Back button is clicked. */
    signal backClicked()
    color: Styles.theme.cardBackground

    ChartView {
        id: chartView
        anchors.fill: parent
        anchors.bottomMargin: 8
        // Software antialiasing is costly on the device; the curve is drawn by the GPU there.
        antialiasing: !AppInterface.isIMXBuild
        legend.visible: false
        backgroundColor: Styles.theme.cardBackground
        ValueAxis {
            id: axisX
            min: 0
            max: spectrumChart.graphData.length
            tickCount: 8
            labelsColor: Styles.color.textDark

        }
        ValueAxis {
            id: axisY
            min: 0
            max: 40000
            tickCount: 8
            labelsColor: Styles.color.textDark
        }
        Text {
            text: "keV"
            x: chartView.plotArea.x + chartView.plotArea.width + 20
            y: chartView.plotArea.y + chartView.plotArea.height
            font.pixelSize: Styles.fontSize.subItem
            color: Styles.color.pureBlackColor
        }
        Text {
            text: "counts/sec"
            x: chartView.plotArea.x - 25
            y: chartView.plotArea.y - 25
            font.pixelSize: Styles.fontSize.subItem
            color: Styles.color.pureBlackColor
        }
        LineSeries {
            id: lineSeries
            // GPU drawing on the i.MX6 (OpenGL ES). Desktop Qt 6 may render with Direct3D,
            // which Qt Charts' OpenGL series do not support, so keep software drawing there.
            useOpenGL: AppInterface.isIMXBuild
            pointsVisible: false
            pointLabelsVisible: false
            color: Styles.color.pureBlackColor
            width: 0.9
            axisX: axisX
            axisY: axisY
        }
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton
            /** @brief X position where the current drag started. */
            property real startX
            /** @brief Y position where the current drag started. */
            property real startY

            onPressed: function(mouse) {
                startX = mouse.x
                startY = mouse.y
            }
            onPositionChanged: function(mouse) {

                let dx = mouse.x - startX
                let dy = mouse.y - startY
                let range = axisX.max - axisX.min
                if (Math.abs(dy) > Math.abs(dx)) {

                    let zoomFactor = 1 + (dy / 300)
                    if (zoomFactor < 0.1)
                        zoomFactor = 0.1

                    let center = (axisX.min + axisX.max) / 2
                    let newRange = range * zoomFactor

                    axisX.min = center - newRange / 2
                    axisX.max = center + newRange / 2

                    if (axisX.min < 0)
                        axisX.min = 0

                    if (axisX.max > spectrumChart.graphData.length - 1)
                        axisX.max = spectrumChart.graphData.length - 1
                }
                else {
                    let moveAmount = dx * range / width
                    axisX.min -= moveAmount
                    axisX.max -= moveAmount

                    if (axisX.min < 0) {
                        axisX.max -= axisX.min
                        axisX.min = 0
                    }

                    if (axisX.max > spectrumChart.graphData.length - 1) {
                        let overflow = axisX.max - (spectrumChart.graphData.length - 1)
                        axisX.min -= overflow
                        axisX.max = spectrumChart.graphData.length - 1
                    }
                }

                startX = mouse.x
                startY = mouse.y
            }
        }
    }

    Button {
        text: "Back"
        anchors.horizontalCenter: parent.horizontalCenter
        onClicked: spectrumChart.backClicked()
    }

    onGraphDataChanged: loadGraph()
    Component.onCompleted: loadGraph()

    /** @brief Shows graphData in the series and fits the axes to it. */
    function loadGraph() {
        // One bulk update instead of one append (and redraw) per channel.
        const maxCount = AppInterface.setSpectrumPoints(lineSeries, spectrumChart.graphData || [])
        const count = spectrumChart.graphData ? spectrumChart.graphData.length : 0
        if (count === 0)
            return

        axisX.max = count - 1
        axisY.max = maxCount * 1.1
    }
    Column {
        id: btnList
        anchors { right: parent.right; verticalCenter: parent.verticalCenter; rightMargin: 15 }
        spacing: 15
        Rectangle {
            id: btn
            width: 60
            height: 60
            radius: 5
            color: Styles.color.transparent
            Text {
                anchors.centerIn: parent
                font{pixelSize: Styles.fontSize.section;family: Styles.font.awesome_6_pro_regular}
                color: Styles.color.pureBlackColor
                text: ""
            }
        }
        Rectangle {
            id: btnSelectingElement
            width: 60
            height: 60
            radius: 5
            color: Styles.color.transparent
            Image {
                anchors.centerIn: parent
                source: "qrc:/icon_PeriodicTable.png"
            }
        }
        Rectangle {
            id: btnChemistry
            width: 60
            height: 60
            radius: 5
            color: Styles.color.transparent
            Text {
                anchors.centerIn: parent
                font{pixelSize: Styles.fontSize.section;family: Styles.font.awesome_6_pro_regular}
                color: Styles.color.pureBlackColor
                text: ""
            }
        }
        Rectangle {
            id: btnpdf
            width: 60
            height: 60
            radius: 5
            color: Styles.color.transparent
            Text {
                anchors.centerIn: parent
                font{pixelSize: Styles.fontSize.section;family: Styles.font.awesome_6_pro_regular}
                color: Styles.color.pureBlackColor
                text: ""
            }
        }
    }

}
