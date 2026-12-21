/**
 * @file
 * The mark at the origin of an open sketch (R-SKT-056 C7, SCR-SKETCH-01.E18 and S13).
 */
#pragma once

#include "drawing.h"
#include "renderer.h"

#include <QColor>

#include <memory>
#include <optional>

struct ViewColours;

/**
 * Draws a circle with a cross at the point that a sketch counts from. Where the member has set that point, the letter O stands beside
 * it, and a smaller cross in the colour of the grid stays at the 0,0 of the plane.
 */
class SketchOriginMark {
public:
    /** Adds it to a picture, under what comes later; `local` is the origin that the member has set, in the axes of the plane. */
    void draw(render::View &view, const ViewColours &colours, const render::Plane &place, const std::optional<render::Vec2> &local);
    /** Where the letter is in the view, in pixels; nothing where there is none. */
    const std::optional<render::Rectangle> &letter() const { return m_letterBox; }

private:
    std::shared_ptr<const render::Body> m_mark, m_cross;
    std::optional<render::Plane> m_place; ///< What they were made for, with the next two.
    std::optional<render::Vec2> m_local;
    double m_pixel = 0;
    std::shared_ptr<const render::Image> m_letter;
    QColor m_ink; ///< What the letter was drawn with, with the next one.
    double m_scale = 0;
    std::optional<render::Rectangle> m_letterBox;
};
