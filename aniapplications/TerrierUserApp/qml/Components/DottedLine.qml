/**
 * @file      qml/Components/DottedLine.qml
 * @brief     Dashed horizontal or vertical separator line.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.Shapes
import Terrier
Item {
    id: dottedLine

    /** @brief Colour of the dots. */
    property color lineColor: Styles.color.dottedLine              // Color of dots
    /** @brief Size of each dot; a line whose width (or height) equals this is drawn vertically (or horizontally). */
    property real dotWidth: 1                                      // Height and width of dot

    Shape {
        id: lineShape
        width: parent.width
        height: parent.height
        ShapePath {
            id: linePath
            strokeColor: dottedLine.lineColor
            strokeWidth: dottedLine.dotWidth
            strokeStyle: ShapePath.DashLine
            dashPattern: [1, 1]
            fillColor: Styles.color.transparent
            startX: 0
            startY: 0
            PathLine {
                x: lineShape.width === dottedLine.dotWidth ? 0 : lineShape.width
                y: lineShape.height === dottedLine.dotWidth ? 0 : lineShape.height
            }
        }
    }
}
