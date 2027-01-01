/**
 * @file
 * A selected sketch drawn where it lies in the model, while no sketch is open (R-SKT-047, SCR-MODEL-01.E7).
 */
#pragma once

#include "ghosts.h"
#include "project.h"
#include "sketch_links.h"
#include "renderer.h"
#include "selection.h"
#include "sketch_canvas.h"
#include "theme.h"
#include "view_layer.h"

#include <QColor>
#include <QFont>
#include <QHash>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QRectF>
#include <QSizeF>
#include <QString>

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

class QLabel;
class QMouseEvent;
class Viewport;

/**
 * Draws each sketch of the selection in place: its plane as a light rectangle around its shapes, the shapes in the accent colour with their
 * regions lightly filled, a red, a green and a blue arrow at its origin for X, Y and the side a positive extrude goes, and a label with its
 * name and what it lies on. What a body hides of the lines is drawn again over the model, dashed and half as strong. The camera does not move.
 *
 * The selection holds a sketch as the item of a body whose ID is that of the sketch (Kind::body); the model tree and the Sketches tab put
 * it there. The drawing takes the pointer (C10 to C12): its curves within 6 px, its filled regions and its label anywhere, its rectangle
 * where nothing of a body is under the pointer, and a face of a body that hides them first. Hovering it lights its curves, a click
 * keeps that sketch selected alone, Shift+click takes it out and a double-click asks to open it. A label that only screen readers and
 * tests meet follows each one, named SCR-MODEL-01.E7.
 */
class SketchInPlace : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Adds itself to the view; the project and the selection must live longer than the view. */
    SketchInPlace(Project &project, Selection &selection, Viewport &view);
    ~SketchInPlace() override;

    /** Whether a sketch is open: then nothing is drawn (C2). */
    void setSketchOpen(bool open);

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool click(const QPointF &at) override;
    /** A selected sketch stays selected on a click or a box on no part of the model, while no sketch is open (#257). */
    bool keepsSelection() const override { return !m_open && !selectedSketches().empty(); }

    /** The drawn sketch whose drawing is under a point of the view (C10); empty for none. */
    QString drawingAt(const QPointF &at);
    /** The sketch whose drawing the pointer is on; empty for none. */
    const QString &hovered() const { return m_hot; }

    /** What the last picture showed of a sketch, for tests and screen readers. */
    struct Shown {
        QString id, label;
        std::array<render::Vec3, 4> corners; ///< Of the rectangle: low x low y, high x low y, high x high y, low x high y.
        render::Vec3 origin;
        std::array<render::Vec3, 3> tips; ///< Of the X, Y and normal arrows.
        QRectF labelPlace;                ///< In units of the view.
        QString spoken;                   ///< What a screen reader says of a linked sketch; else empty.
    };
    const std::vector<Shown> &shown() const { return m_shown; }

    /** The sketches in the selection, in its order, that the project has. */
    std::vector<QString> selectedSketches() const;
    /** The label of a sketch, such as "Sketch 2 · on Side 1 of Extrude 1" (C6, C9). */
    QString labelOf(const SketchState &sketch) const;

    /** How many layers of the view one sketch takes; a sketch is left out when they are not free. */
    static constexpr std::size_t LAYERS_EACH = 11;

signals:
    /** A drawn sketch was double-clicked (C11). */
    void openWanted(const QString &sketch);

private:
    /** What does not change with the camera, and what does, for one size of a unit of the view. */
    struct Built {
        SketchState sketch;
        std::array<render::Vec2, 4> corners;
        std::shared_ptr<const render::Body> plane, fills, curves;
        render::Lines border, lines; ///< Of the rectangle and the shapes, in space, for the dashes.
        QString label;
        SourceLink link; ///< To the source of a linked sketch.
        double unit = 0;
        std::array<std::shared_ptr<const render::Body>, 3> arrows, hiddenArrows;
        std::shared_ptr<const render::Body> hiddenBorder, hiddenLines;
        std::array<render::Vec3, 3> tips;
    };
    /** A label as a picture. */
    struct Text {
        QString words;
        bool isLinked = false;
        double pixels = 0, scale = 0;
        QFont font;
        QColor text, ground, edge;
        std::shared_ptr<const render::Image> image;
        QSizeF size; ///< In units of the view.
    };

    Built *built(const QString &id);
    static void measure(Built &built, double unit);
    const Text &paint(const QString &id, const Built &built, const ViewColours &colours);
    QRectF placeLabel(const render::View &view, const Built &built, const QSizeF &size) const;
    void forget();
    void follow();

    Project &m_project;
    Selection &m_selection;
    Viewport &m_view;
    bool m_open = false, m_follows = false;
    bool m_shift = false;  ///< Whether Shift was held at the last press.
    QString m_hot;         ///< The sketch whose drawing the pointer is on.
    QHash<QString, std::optional<Built>> m_built; ///< By sketch; nothing for one that cannot be read.
    QHash<QString, Text> m_texts;
    std::vector<Shown> m_shown;
    QList<QPointer<QLabel>> m_labels; ///< For screen readers; they paint nothing.
};
