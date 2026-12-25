/**
 * @file
 * The signs for the rules of a sketch.
 */
#pragma once

#include "renderer.h"

#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>

#include <vector>

class QPainter;

/** How strongly the rest of a sketch is drawn while the pointer is on a rule: its shapes, marks and sizes (R-SKT-050 C3). */
inline constexpr float DIMMED = 0.35F;

/** A rule, and where its sign stands in the sketch. */
struct SketchMark {
    QString rule; ///< Such as `horizontal`, as the core calls it.
    render::Vec2 at;
};

/** A sign and its place in the view. */
struct SketchSign {
    /** What it says besides. */
    enum class Tone {
        plain,
        wrong,
        lit,
        ghost, ///< The size that a click would place.
        quiet  ///< One that it would place somewhere else.
    };
    QString rule; ///< Or `warning` for a triangle, `link` for what is taken over from elsewhere, `reference` for another sketch that
                  ///< is shown, or `group` for the letter of an equal group.
    QPointF at;   ///< What it stands beside.
    QString text = {};      ///< After the sign: the letter of an equal set. Alone, without a sign, it is the size of a dimension.
    Tone tone = Tone::plain;
    bool named = false; ///< Whether a parameter gives the size (R-PRM-008 C1).
    bool measured = false; ///< Whether the size only measures (R-SKT-031 C3).
    bool centred = false;  ///< Stands right on its place, where room was made for it.
    bool drafted = false;  ///< A size as on a drawing: plain text on a halo, without a pill (R-SKT-033 C2).
    bool faded = false;    ///< Drawn at DIMMED, as the pointer is on another rule (R-SKT-050 C3).
};

/** How large a sign is in the view. `pixels` is how many pixels of the screen one of the window has. */
QSizeF sizeOf(const SketchSign &sign, double pixels);

/** Draws the sign of a rule with the pen of a painter, in a square from 0 to 18. */
void drawRule(QPainter &painter, const QString &rule);

/**
 * Adds the signs to a picture, SCR-SKETCH-01.E5. Each stands a little beside its place, and those of one place stand next to each other;
 * one that is centred stays where it is, so it comes before the others.
 * @param pixels how many pixels of the screen one of the window has
 * @return where they are in the view
 */
std::vector<QRectF> addSigns(render::View &view, const std::vector<SketchSign> &signs, double pixels);
/**
 * Adds the signs as addSigns() does, but one for which `mayGiveWay` is true is never drawn over another sign or a centred one, and stands
 * within markRoom::REACH boxes of its place: beside it to the right and up, or else down, or on the left; where there is no room it is left
 * out (R-SKT-046 C4). A centred one that gives way is left out where it would lie over one that is there already.
 * @return where they are in the view; an empty box for one that is left out
 */
std::vector<QRectF> placeSigns(render::View &view, const std::vector<SketchSign> &signs, const std::vector<bool> &mayGiveWay, double pixels);
