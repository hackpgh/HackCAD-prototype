/**
 * @file
 * From a widget to the window handle that the renderer draws into; what differs between the systems is behind this.
 */
#pragma once

#include "renderer.h"

#include <QWidget>

/** Whether widgets have windows of their own that can be drawn into: not without a display, and not on Wayland yet. */
bool hasNativeWindows();

/** The window of a widget, which must have the attribute WA_NativeWindow. On macOS, adds a layer to draw into to its view. */
render::Window nativeWindow(const QWidget &widget);

/** Fits what nativeWindow() added to the size and the screen scale of the widget. */
void fitNativeWindow(const render::Window &window, const QWidget &widget);

/** Takes away what nativeWindow() added, so that the widget can be painted by Qt. */
void releaseNativeWindow(const render::Window &window);
