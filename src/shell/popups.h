/**
 * @file
 * Popups of a field that leave the keys to it.
 */
#pragma once

#include <QRect>
#include <QWidget>

/** Makes a widget one that stands over all windows and never takes the keys from the field that it belongs to. */
void standOver(QWidget &popup);

/** Where a widget is on the screen. */
QRect onScreen(const QWidget &widget);

/** Where something of this size stands below a place on the screen of a widget, or above it when there is no room below. */
QPoint pointBelow(const QWidget &widget, const QSize &size, const QRect &place);

/**
 * Shows a popup below a place on the screen, or above it when there is no room below. It hides when the window moves, because it
 * does not move along.
 */
void showBelow(QWidget &popup, const QRect &place);
