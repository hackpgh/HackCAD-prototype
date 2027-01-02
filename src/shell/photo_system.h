/**
 * @file
 * The pictures that the operating system reads where Qt can't (R-ELEC-039 C1): HEIC, as phones save photos, and JPEG where the Qt beside
 * HackCAD comes without it.
 */
#pragma once

#include <QByteArray>
#include <QImage>
#include <QSize>
#include <QString>

#include <functional>

namespace photo_system {

/** Whether this system reads this kind, "heic" or "jpeg". */
bool reads(const QByteArray &kind);

/** Opens such a picture upright, with the limits of photo_file; a null picture and the reason when it can't. */
QImage read(const QByteArray &bytes, QString &problem);

/**
 * Opens a JPEG picture as large as it is and with the values that are in it, neither turned nor converted to other colours, for what
 * measures in it (R-CAM-031 C3): grey or red, green and blue with 8 bits.
 * @param refusalFor says from the size in the head why it is not taken, before it is unpacked; empty when it is
 */
QImage readExact(const QByteArray &bytes, const std::function<QString(const QSize &)> &refusalFor, QString &problem);

} // namespace photo_system
