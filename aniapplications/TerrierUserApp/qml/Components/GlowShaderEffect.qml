/**
 * @file      qml/Components/GlowShaderEffect.qml
 * @brief     Shader effect used to render a glow around an image source.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

import QtQuick

ShaderEffect {
    id: glowShaderEffect
    /** @brief Glow spread in pixels. */
    property int spread: 2
    /** @brief Spread expressed in texture coordinates. */
    property variant delta: Qt.size(spread / width, spread / height)
    /** @brief Texture the glow is computed from. */
    property variant source: null
    fragmentShader: ""
}
