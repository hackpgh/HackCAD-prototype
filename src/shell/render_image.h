/**
 * @file
 * A picture painted with Qt, handed to the renderer.
 */
#pragma once

#include "renderer.h"

#include <memory>

class QImage;
class QString;

/** The pixels of a picture in QImage::Format_RGBA8888_Premultiplied, row by row from the top, as the renderer takes them. */
std::shared_ptr<render::Image> renderImage(const QImage &picture);

/**
 * A value in a small rounded box, as the labels in the 3D view have it (SCR-MODEL-05 E8, SCR-SHELL-10 E5); a cut puts its icon, a
 * circle with a bar, before it. `ratio` is the device pixels of one pixel of the view.
 */
QImage valuePicture(const QString &text, bool cuts, double ratio);
