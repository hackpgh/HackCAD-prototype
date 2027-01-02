/**
 * @file
 * The pictures that the operating system reads where Qt can't (R-ELEC-039 C1): HEIC, as phones save photos, and JPEG where the Qt beside
 * HackCAD comes without it.
 */
#pragma once

#include <QByteArray>
#include <QImage>
#include <QString>

namespace photo_system {

/** Whether this system reads this kind, "heic" or "jpeg". */
bool reads(const QByteArray &kind);

/** Opens such a picture upright, with the limits of photo_file; a null picture and the reason when it can't. */
QImage read(const QByteArray &bytes, QString &problem);

} // namespace photo_system
