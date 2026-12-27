/**
 * @file
 * What a turning profile shows beside its shapes: the centre line, the other half and what is wrong with it (SCR-WOOD-06).
 */
#pragma once

#include "drawing.h"
#include "renderer.h"

#include <QJsonArray>
#include <QJsonObject>

#include <memory>

struct SketchState;

/**
 * Drawn with the shapes of an open sketch when it is a turning profile. The centre line is the axis of the blank, in dashes and dots
 * (E1); the other half of the outline is its mirror image, dashed and faint, and cannot be clicked (E2, R-WOOD-013 C3).
 */
class TurningPicture {
public:
    /** Whether a sketch is a turning profile. */
    static bool isFor(const SketchState &sketch);
    /** Whether a shape of a turning profile is its centre line. */
    static bool isCentreLine(const QJsonObject &entity);

    /** Forgets what was drawn, as the sketch is another one now. */
    void reset();
    /** What is wrong with the profile, as the view `turning` of the core gives it (R-WOOD-013 C6). */
    void setFaults(const QJsonArray &faults);
    /** Adds what goes under the shapes: the centre line and the other half. @param pixel in mm, at the sketch */
    void drawUnder(render::View &view, const SketchState &sketch, const render::Colour &line, double pixel);
    /** Adds the marks of what is wrong, over the shapes. */
    void drawFaults(render::View &view, const SketchState &sketch, const render::Colour &line, double pixel);

private:
    QJsonArray m_faults;
    std::shared_ptr<const render::Body> m_centre, m_ghost, m_wrong;
    double m_pixel = 0, m_wrongPixel = 0;
};
