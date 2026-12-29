/**
 * @file
 * Small pictures of the bits by their type (SCR-CAM-06 E1).
 */
#pragma once

#include <QIcon>
#include <QPalette>
#include <QString>

/** A bit seen from the side, in the colours of a palette: its shank above and below it the shape that cuts. `type` is `bit.type` in the schema. */
QIcon bitIcon(const QString &type, const QPalette &palette);
