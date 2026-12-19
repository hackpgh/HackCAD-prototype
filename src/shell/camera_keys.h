/**
 * @file
 * What scrolling and dragging do to the camera, by the keys held and how scrolling begins (R-VIEW-002 C1-C3, C10-C12, C17).
 * The only place that says so.
 */
#pragma once

#include "settings.h"

#include <Qt>

/** A way to move the camera. */
enum class CameraMove { Zoom, Orbit, Pan };

/** Whether Qt names the keys as on a Mac: the Control key is "Meta" there, because Command is "Control". */
#ifdef Q_OS_MACOS
constexpr bool MAC_KEYS = true;
#else
constexpr bool MAC_KEYS = false;
#endif

/** What scrolling does, the same in both styles of navigation. */
constexpr CameraMove scrollMove(Qt::KeyboardModifiers keys, bool mac = MAC_KEYS) {
    if (keys.testFlag(Qt::AltModifier)) // Option on a Mac
        return CameraMove::Orbit;
    return keys.testFlag(mac ? Qt::MetaModifier : Qt::ControlModifier) ? CameraMove::Pan : CameraMove::Zoom;
}

/** What scrolling with no key held does, by how it first moved: up or down zooms, sideways (or as much) pans. */
constexpr CameraMove plainScrollMove(double sideways, double upOrDown) {
    return (upOrDown < 0 ? -upOrDown : upOrDown) > (sideways < 0 ? -sideways : sideways) ? CameraMove::Zoom : CameraMove::Pan;
}

/** What a drag with the middle button does, and with it a left drag while Option (Alt) is held. */
constexpr CameraMove middleDragMove(Qt::KeyboardModifiers keys, Navigation navigation) {
    return keys.testFlag(Qt::ShiftModifier) == (navigation == Navigation::SketchUp) ? CameraMove::Pan : CameraMove::Orbit;
}
