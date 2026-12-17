/**
 * @file
 * The switches in the hint bar for the marks of a sketch and for how its sizes are labelled.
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

/** "Guided" and "Standard", SCR-SKETCH-04.E6: how the sizes of every open sketch are labelled (R-SKT-033 C4). It keeps to the member's setting. */
class StyleToggle : public QWidget {
    Q_OBJECT
public:
    explicit StyleToggle(Settings &settings, QWidget *parent = nullptr);
};
