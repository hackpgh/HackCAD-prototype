/**
 * @file
 * A picture painted with Qt, handed to the renderer.
 */
#pragma once

#include "renderer.h"

#include <memory>

class QImage;

/** The pixels of a picture in QImage::Format_RGBA8888_Premultiplied, row by row from the top, as the renderer takes them. */
std::shared_ptr<render::Image> renderImage(const QImage &picture);
