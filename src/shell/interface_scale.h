/**
 * @file
 * How large the interface is: the scale that the member chose, on top of that of the system (R-APP-026 C1).
 *
 * Sizes in the code are those at 100 %. What draws itself asks scaled() each time; what is set once on a widget or a layout goes
 * through whenScaled() or one of the functions below it, and follows when the scale changes.
 */
#pragma once

#include <QPoint>
#include <QSize>

#include <functional>

class QBoxLayout;
class QLayout;
class QObject;
class QWidget;

/** The smallest and the largest scale, and the steps between, in percent. */
inline constexpr int SMALLEST_SCALE = 100, LARGEST_SCALE = 200, SCALE_STEP = 25;

/** The scale there is that is nearest to a number of percent. */
int nearestScale(int percent);

/** How many times as large as at 100 % the interface is now: from 1 to 2. */
double interfaceScale();

/** A length at 100 % as long as it is now; never 0 when it was not. */
int scaled(int length);
/** The same without rounding, for what is painted. */
double scaled(double length);
/** A size at 100 % as large as it is now. */
QSize scaled(const QSize &size);

/** Calls a function now, and after every change of the scale for as long as `owner` lives. The letters have their new size by then. */
void whenScaled(QObject &owner, const std::function<void()> &fit);

/** Gives a window the size it wants after every change of the scale, or that of its screen: smaller too, when the scale became smaller. */
void fitWhenScaled(QWidget &window, const std::function<QSize()> &wanted);

/** Gives a layout margins that follow the scale. */
void setScaledMargins(QLayout &layout, int left, int top, int right, int bottom);
/** Gives a layout the same margin on all sides. */
void setScaledMargins(QLayout &layout, int around);
/** Gives a widget the same margin on all sides. */
void setScaledMargins(QWidget &widget, int around);
/** Gives a layout a spacing that follows the scale. */
void setScaledSpacing(QLayout &layout, int spacing);
/** Adds an empty place to a layout that follows the scale. */
void addScaledSpace(QBoxLayout &layout, int length);
/** Gives a widget a fixed width that follows the scale. */
void setScaledFixedWidth(QWidget &widget, int width);
/** Gives a widget a fixed size that follows the scale. */
void setScaledFixedSize(QWidget &widget, const QSize &size);
/** Gives a widget a least width that follows the scale. */
void setScaledMinimumWidth(QWidget &widget, int width);
/** Gives a widget a least size that follows the scale. */
void setScaledMinimumSize(QWidget &widget, const QSize &size);
/** Gives a widget a greatest width that follows the scale. */
void setScaledMaximumWidth(QWidget &widget, int width);

/** Makes the buttons and fields of a dialog at least 24 high at 100 %, so that they can be hit (R-APP-026 C7); for when all are in it.
 *  Then asks everything how large it is: a window has the size that it has when the scale changes to this one. */
void makeRoomToHit(QWidget &dialog);

/** Gives everything in a window its own letters, and forgets the sizes that layouts keep from before. Qt does so when the window shows. */
void askSizesAgain(QWidget &window);

/** The size that a window's contents ask for, with as many lines as its texts need at that width. */
QSize naturalSize(const QWidget &window);
/** How large a window may be on its screen, with its frame and title bar. */
QSize roomFor(const QWidget &window);
/** Gives a window a size, or that of its screen when that is smaller, and moves it so that all of it can be seen. */
void fitToScreen(QWidget &window, const QSize &wanted);
/** Shows a popup of a window beside a point of it, on the other side when the screen has no room, and all of it on the screen. */
void showBeside(QWidget &popup, const QPoint &point);

/** Makes the fonts of the app as large as the scale says, each from its size at 100 %. Until the first change Qt's own stay. */
void applyInterfaceFonts();
/** Changes the scale at once, in percent: the style, the fonts, then everything that whenScaled() knows. */
void setInterfaceScale(int percent);
