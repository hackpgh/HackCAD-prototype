// What tests do on a computer without a graphics device.
#pragma once

#include "renderer.h"

#include <QString>
#include <QtEnvironmentVariables>

// Why there is nothing to draw with, or nothing at all when there is. Where HACKCAD_REQUIRE_GRAPHICS is set, as in the automatic
// builds, a test should fail instead of being skipped.
inline QString missingGraphics() {
    render::Renderer renderer;
    if (renderer.start({}))
        return {};
    return QString::fromStdString(renderer.problem().reason + " " + renderer.problem().details);
}

inline bool graphicsRequired() { return qEnvironmentVariableIntValue("HACKCAD_REQUIRE_GRAPHICS") != 0; }
