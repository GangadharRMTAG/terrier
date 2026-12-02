/**
 * @file      qml/Components/CustomRadioButton.qml
 * @brief     Application-styled radio-button control.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.Controls
import Terrier

RadioButton {
    id: optionButton

    /** @brief Height of the radio button row. */
    property int rbHeight: Styles.theme.scaleHeight(44)

    spacing: Styles.theme.scaleWidth(10)
    hoverEnabled: false

    indicator: AppText {
        height: optionButton.rbHeight
        width: optionButton.rbHeight
        text: optionButton.checked ?"" : ""
        anchors.verticalCenter: parent.verticalCenter
        color: optionButton.checked ? Styles.color.checkBoxBlue : Styles.color.checkBoxBlack
        font.family: Styles.font.awesome_6_pro_regular
        font.pixelSize: Styles.fixedFontSize.largeHeader
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    contentItem: AppText {
        text: optionButton.text
        anchors.left: parent.left
        verticalAlignment: Text.AlignVCenter
        height: optionButton.rbHeight
        leftPadding: optionButton.indicator.width + optionButton.spacing
        color: Styles.theme.darkShade
        font.pixelSize: Styles.fontSize.item
    }
}
