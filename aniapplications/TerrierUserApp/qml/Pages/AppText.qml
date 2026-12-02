/**
 * @file      qml/Pages/AppText.qml
 * @brief     The application's consistently styled text primitive.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

pragma ComponentBehavior: Bound
import QtQuick
import Terrier

Text {
    id: appText

    /** @brief Shows the full text on press-and-hold when it is elided. */
    property bool hasTooltip: true

    font.pixelSize: Styles.fontSize.item
    font.family: Styles.font.family
    color: Styles.color.textDark
    elide: Text.ElideRight
    minimumPixelSize: Styles.fontSize.xs
    fontSizeMode: Text.Fit
    verticalAlignment: Text.AlignVCenter
    Loader {
        sourceComponent: (appText.truncated && appText.hasTooltip) ? toolTipComponent : undefined
        anchors.fill: parent
    }
    Component {
        id: toolTipComponent
        Item {
            anchors.fill: parent
            MouseArea {
                anchors {fill: parent}
                onPressAndHold: {
                    mainWindow.toolTip.setToolTip(parent, appText.text, true)
                }
            }
        }
    }
}
