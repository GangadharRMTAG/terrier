/**
 * @file      qml/Components/CustomCheckBox.qml
 * @brief     Application-styled check box control.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import QtQuick.Controls
import Terrier

CheckBox {
    id: chkBox

    /** @brief Pixel size of the label and check mark glyph. */
    property int fontSize: Styles.fontSize.item
    /** @brief Height of the check box row. */
    property int cbHeight: Styles.size.checkBoxHeight

    spacing: 10
    hoverEnabled: false
    opacity: enabled ? 1 : 0.3

    indicator: AppText {
        width: chkBox.cbHeight
        height: width
        anchors.verticalCenter: parent.verticalCenter
        text: chkBox.checked ? "" : ""
        color: chkBox.checked ? Styles.color.checkBoxBlue : Styles.color.checkBoxBlack
        font.family: Styles.font.awesome_6_pro_regular
        font.pixelSize: Styles.fixedFontSize.largeHeader
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    contentItem: AppText {
        text: chkBox.text
        color: Styles.theme.darkShade
        font.pixelSize: chkBox.fontSize
        leftPadding: chkBox.indicator.width + chkBox.spacing
        verticalAlignment: Text.AlignVCenter
    }
}
