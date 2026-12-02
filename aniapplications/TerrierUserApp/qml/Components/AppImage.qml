/**
 * @file      qml/Components/AppImage.qml
 * @brief     Image item with optional colorize tint and glow effect.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick
import Terrier

Item {
    id: appImage
    /** @brief Image source URL. */
    property alias source: img.source
    /** @brief Tint colour applied to the image; transparent shows the original image. */
    property alias color: colorizeShaderEffect.tint
    /** @brief Image fill mode. */
    property alias fillMode: img.fillMode
    /** @brief Size the image is decoded at. */
    property alias sourceSize: img.sourceSize
    /** @brief Scale factor of the image. */
    property alias scale: img.scale
    /** @brief Width of the painted image (read-only). */
    property alias paintedWidth: img.paintedWidth
    /** @brief Height of the painted image (read-only). */
    property alias paintedHeight: img.paintedHeight

    /** @brief Draws a glow around the image when @c true. */
    property bool enableGlow: false
    height: img.sourceSize.height
    width: img.sourceSize.width

    Item {
        id: theItem
        width: appImage.width
        height: appImage.height
        Image {
            id: img
            anchors.fill: parent
            fillMode: Image.PreserveAspectFit
        }
    }

    ShaderEffectSource {
        id: theSource
        sourceItem: theItem
    }

    ShaderEffectSource {
        id:colorizeSource
        sourceItem: colorizeShaderEffect
    }

    ShaderEffect {
        id: colorizeShaderEffect
        width: appImage.width
        height: appImage.height
        visible: !Qt.colorEqual(colorizeShaderEffect.tint,"transparent")
        /** @brief Texture source of the colorize shader. */
        property variant source: theSource
        /** @brief Colour the image is tinted with. */
        property color tint: "transparent"
        fragmentShader: ""
    }

    GlowShaderEffect {
        id: glowShaderEffect
        width: appImage.width
        height: appImage.height
        visible: appImage.enableGlow
        source: Qt.colorEqual(colorizeShaderEffect.tint,"transparent") ? theItem : colorizeSource
    }
}
