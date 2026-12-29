/**
 * @file
 * The pictures of the view buttons, drawn in the colour of their letters.
 */
#pragma once

#include <cstdint>

class QColor;
class QPainter;
class QPalette;
namespace render {
enum class Display : std::uint8_t;
}

/** The side of the square that all of them are drawn in. */
inline constexpr int PICTURE_SIDE = 20;

/** The view cube: a small cube seen from a corner. */
void drawCube(QPainter &painter, const QPalette &palette);
/** A box as the bodies are drawn in one of the displays: its faces, its edges, also those behind, or both. */
void drawDisplay(QPainter &painter, const QPalette &palette, render::Display display);
/** An open hand: four fingers, the thumb and the palm. */
void drawHand(QPainter &painter, const QPalette &palette);
/** Two arrows that turn around the middle. */
void drawTurning(QPainter &painter, const QPalette &palette);
/** The same in any colour, with lines of any width, as for a pointer that is seen on everything. */
void drawTurning(QPainter &painter, const QColor &colour, double width);
/** A floor grid seen from the front in perspective: its lines run together towards the back. */
void drawFloorGrid(QPainter &painter, const QPalette &palette);
/** The same grid seen from above, flat: all its lines parallel, in even squares. */
void drawFlatGrid(QPainter &painter, const QPalette &palette);
