/**
 * @file
 * The switch in the hint bar for the marks of a sketch.
 */
#pragma once

#include "settings.h"

#include <QWidget>

/** "Show all", "Show dimensions" and "Show none", SCR-SKETCH-01.E6. It keeps to the setting, which is the member's. */
class MarkToggle : public QWidget {
    Q_OBJECT
public:
    explicit MarkToggle(Settings &settings, QWidget *parent = nullptr);
};
