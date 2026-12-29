/**
 * @file
 * What the 3D view shows of a sketch, and where it is seen from.
 */
#pragma once

#include "drawing.h"
#include "project.h"
#include "renderer.h"
#include "sketch_axes.h"
#include "sketch_origin_mark.h"
#include "sketch_rulers.h"
#include "sketch_rules.h"
#include "turning_picture.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

struct ViewColours;

/** A sketch as the view `sketch` of the core gives it. */
struct SketchState {
    QString id, name, part;
    bool lostFace = false; ///< Then the place is the last one that is known.
    render::Plane place;
    std::optional<render::Vec2> origin; ///< Where the member has set the point that the sketch counts from (R-SKT-056); else it is 0,0.
    /** The point that the sketch counts from, in the axes of its plane, as everything here is. */
    render::Vec2 originAt() const { return origin.value_or(render::Vec2{}); }
    /** The plane with that point as its origin, for what counts from there: the grid and the axes. */
    render::Plane counted() const { return {place.at(originAt()), place.x, place.normal}; }
    double width = 0, height = 0; ///< Of the face, along x and across; 0 on a plane.
    QJsonArray entities, constraints, crossings;
    QJsonArray patterns; ///< As the view `sketch` has them, for SketchPattern (R-SKT-014).
    QJsonArray dimensions; ///< Where each size measures, for dimension_lines.h.
    /** A closed region, R-SKT-011. */
    struct Region {
        QString name;
        std::vector<std::vector<render::Vec2>> outlines; ///< The outer one first, then those of its holes; of a text those of all its letters.
        bool isText = false; ///< Then a point is in it when it is in an odd number of the outlines, and `name` is the line of the text.
    };
    std::vector<Region> regions;
    /** A line of text, R-SKT-042: the line at its foot stands for all of it. */
    struct Text {
        QString line, words, font, align, height; ///< The height as the member typed it: a size or a formula.
        QStringList missing;                      ///< The characters that its font does not have.
    };
    std::vector<Text> texts;
    /** The text of a line, by its ID; null for a line that is none. */
    const Text *text(const QString &line) const;
    /** The outlines of a text's letters, by the ID of its line; null when it has none. */
    const Region *letters(const QString &line) const;
    /** Another sketch that is shown in this one, R-SKT-041. */
    struct Overlay {
        QString id, sketch, name; ///< `sketch` is empty for the shape of a library part, which follows nothing.
        bool hidden = false, lost = false, mirrored = false;
        int rotation = 0;   ///< Quarter turns to the left, after the mirror.
        render::Vec2 shift;  ///< From where the other sketch lies, in the axes of this one.

        bool operator==(const Overlay &) const = default;
    };
    std::vector<Overlay> overlays; ///< The shapes of those that are hidden are not among `entities`.
    /** A reference by its ID; null for none. */
    const Overlay *overlay(const QString &wanted) const;
    QJsonObject attachment; ///< Empty for the Top plane.
    QString faceWords;      ///< The face of the attachment as people call it, such as "Side 2"; empty on a plane.
};

/** The reference that a shape of a sketch belongs to, by its ID; empty for a shape of the sketch itself. */
inline QString overlayOf(const QJsonObject &entity) { return entity[QLatin1String("overlay")][QLatin1String("of")].toString(); }

/** Reads a sketch; nothing when there is none with this ID. */
std::optional<SketchState> readSketch(const Project &project, const QString &id);
/** A handle on a point of a shape, SCR-SKETCH-01.A1: solid where nothing moves any more, a ring where something does. */
struct SketchHandle {
    render::Vec2 at;
    ShapeState state;
};
/** The handles of a sketch, one at each place: where a shape is in conflict or held, that counts for the place. */
std::vector<SketchHandle> handlesOf(const SketchState &sketch, const std::function<ShapeState(const QString &)> &stateOf);

/** The surfaces of all regions of a sketch, in its plane; null when it has none. */
std::shared_ptr<const render::Body> regionFills(const SketchState &sketch);

/** A sketch as the model shows it in its place, R-SKT-047 C2 and R-HIST-011 C9. */
struct SketchDrawing {
    std::array<render::Vec2, 4> corners; ///< Of the rectangle of its plane: low x low y, high x low y, high x high y, low x high y.
    std::shared_ptr<const render::Body> plane, fills, curves; ///< The rectangle, the regions and the shapes; null where there are none.
    std::vector<std::vector<render::Vec3>> border, lines;    ///< The rectangle and the shapes in space.
};
/**
 * Draws a sketch in its plane: its shapes without those only there to help, its regions, and a rectangle 15 % of their larger side
 * around them; around the origin as large as the origin planes for one without shapes.
 */
SketchDrawing drawSketch(const SketchState &sketch);

/** A plane as the core writes it. */
render::Plane readPlane(const QJsonObject &plane);
/** Three numbers as the core writes them. */
render::Vec3 readVector(const QJsonArray &numbers);
/** The steps of a grid for the units of a project. */
render::GridSteps gridSteps(const Project &project);

/**
 * A camera that looks straight at a plane and shows a rectangle around its origin, all shapes on it and one more point. It is upright; from above
 * or below it stands so that a direction of the sketch is level, as near to the front view as that goes.
 */
render::Camera straightOn(const SketchState &sketch, const render::Camera &now, const render::Size &view,
                          const std::optional<render::Vec3> &also = {});

/**
 * Adds the grid, the regions, the axes, the rulers, the origin and the shapes of a sketch to the view, SCR-SKETCH-01.E3 and E10, and a plane that is on
 * offer. How a shape is held shows by its colour and by its handles; what is only there to help is thin and dashed.
 */
class SketchCanvas {
public:
    /** Shows a sketch, or none. */
    void show(std::optional<SketchState> sketch);
    /** How the shapes are held, from now on; all of them are free before the first call. */
    void setStates(std::function<ShapeState(const QString &)> stateOf);
    /** Shows a piece of a plane around a point of it, or none. */
    void offer(std::optional<render::Plane> plane);
    /** Draws the outline of a region thicker, as the pointer is in it, or none. */
    void hover(std::optional<std::size_t> region);
    /** Leaves out the letters of a text, by its line, as somebody is changing them; none for an empty ID. */
    void hideText(const QString &line);
    /** Adds them to a picture; dimmed while the pointer is on a rule, but for the shapes in conflict (R-SKT-050 C3). */
    void draw(render::View &view, const ViewColours &colours, const Project &project, bool dimmed = false);
    /** Marks what is wrong with a turning profile, as the view `turning` of the core gives it; none for another sketch. */
    void setTurningFaults(const QJsonArray &faults) { m_turning.setFaults(faults); }
    /** What the edges of the view say, SCR-SKETCH-01.E17. */
    const SketchRulers &rulers() const { return m_rulers; }
    /** The mark at the origin, SCR-SKETCH-01.E18. */
    const SketchOriginMark &originMark() const { return m_mark; }
    /** The crossing of the grid, as it was drawn last, that is nearest to a point of the sketch. */
    render::Vec2 crossingNear(const render::Vec2 &point) const;

private:
    void drawGrid(render::View &view, const ViewColours &colours, render::GridSteps steps);
    void drawShapes(render::View &view, const ViewColours &colours, double pixel, bool dimmed);
    void drawCrossings(render::View &view, double pixel);

    std::optional<SketchState> m_sketch;
    QString m_hiddenText;
    std::optional<render::Plane> m_offer;
    std::shared_ptr<const render::Body> m_grid, m_fills, m_outline, m_crossings, m_offered;
    std::function<ShapeState(const QString &)> m_stateOf = [](const QString &) { return ShapeState::Free; };
    SketchAxes m_axes;
    SketchRulers m_rulers;
    SketchOriginMark m_mark;
    TurningPicture m_turning;
    /** Lines of one state, or the handles of one. */
    struct Shapes {
        ShapeState state;
        bool isThin;    ///< Construction lines.
        bool isHandles;
        std::shared_ptr<const render::Body> body;
    };
    std::vector<Shapes> m_shapes;
    double m_step = 0, m_shapesPixel = 0, m_crossingPixel = 0, m_offerPixel = 0;
    render::Vec2 m_middle;
    int m_lines = 0;
};
