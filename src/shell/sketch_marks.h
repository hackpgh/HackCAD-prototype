/**
 * @file
 * The marks of the rules of a sketch, in the 3D view.
 */
#pragma once

#include "dimension_lines.h"
#include "mark_room.h"
#include "settings.h"
#include "sketch_canvas.h"
#include "sketch_geometry.h"
#include "sketch_glyphs.h"
#include "sketch_rules.h"
#include "viewport.h"
#include "view_layer.h"

#include <QObject>
#include <QPointF>
#include <QRectF>
#include <QSize>
#include <QSet>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>
#include <utility>
#include <vector>

class QKeyEvent;
class QMouseEvent;

/** What the label of a dimension says (R-SKT-031 C3). `now` is its size as the sketch has it now. */
QString sizeText(const SketchRow &row, const QString &now);
/** `45 mm` as the labels have it, which leave the unit out; `45°` stays. */
QString withoutUnit(const QString &size);

/**
 * Shows each rule of the open sketch at its geometry, SCR-SKETCH-01.E5: a sign, or the size of a dimension, and a triangle beside what
 * fights others. The pointer on one lights all that it ties, a click chooses it, and Delete removes the chosen one (R-SKT-018).
 */
class SketchMarks : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Works in a view. The rules must live longer. */
    SketchMarks(SketchRules &rules, Viewport &viewport, QObject *parent);

    /** Shows the rules of a sketch as it is now, or nothing. */
    void setSketch(const std::optional<SketchState> &sketch);
    /** Says which shapes are selected or under the pointer: their marks stay however small the sketch is (R-SKT-046 C5). */
    void setHeld(std::function<bool(const QString &shape)> isHeld) { m_isHeld = std::move(isHeld); }
    /** How many marks the filter shows that the view leaves out, as the sketch is too small on screen for them (R-SKT-046). */
    int hidden() const { return m_hidden; }
    /** Shows the label of a dimension somewhere else while it is dragged, or where it belongs for an empty rule. */
    void drag(const QString &rule, const render::Vec2 &at);
    /** Whether the pointer and the keys are for this now. */
    void setActive(bool active);
    /** Which marks there are. Those of rules that fight others are always there (R-SKT-018 C7). */
    void setFilter(MarkFilter filter);
    /** How the sizes are labelled (R-SKT-033). Only the labels change: every line and every place stays (C3). */
    void setStyle(DimensionStyle style);
    DimensionStyle style() const { return m_style; }
    /**
     * What the labels say in a style, in the order in which they are drawn: each size, and in the Guided style the letter of an equal group
     * and the tags `= A` on its other members. Nothing is filtered.
     */
    QStringList labels(DimensionStyle style);
    /** The labels of a drawing sheet or an export: always Standard, whatever the member chose (R-SKT-033 C9). */
    QStringList drawingLabels() { return labels(DimensionStyle::Standard); }

    /** One mark. */
    struct Mark {
        QString rule; ///< Names the row; empty for what only says something about a shape.
        SketchSign sign;
        QRectF box; ///< In the view, since it was drawn.
        bool isSize = false; ///< The label of a dimension, with lines of its own.
        QString shape = {};  ///< Of a link, the shape that is taken over.
    };
    /** Those that were drawn last. */
    const std::vector<Mark> &marks() const { return m_marks; }
    /** A dimension as it is drawn. */
    struct Size {
        DimensionShape shape;
        render::Vec2 at;   ///< The middle of its label,
        render::Vec2 line; ///< and where its line goes through (R-SKT-032 C4).
        SketchSign::Tone tone;
    };
    /** The dimensions that were drawn last. */
    const std::vector<Size> &sizes() const { return m_sizes; }
    /** Puts the marks where the next picture has them, for what must know it before. */
    void layOut();
    /** How the sketch is seen now. Only while there is one. */
    SketchSight sight() const;
    /** Whether a mark is at a place. */
    bool covers(const QPointF &at) { return m_active && find(at); }
    /** The mark of a rule at a place, as the view is now (not only as it was drawn last); null when there is none. */
    const Mark *find(const QPointF &at);

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;
    bool key(QKeyEvent &event) override;

signals:
    /** A mark was clicked, by the rule; with Shift it is chosen besides the others. */
    void clicked(const QString &rule, bool also);
    /** hidden() is different since the view was drawn last. */
    void hiddenChanged(int count);

private:
    void layOut(render::View &view);
    /**
     * What the marks were laid out for. A click may come before the view is drawn again after the camera moved or the view changed its
     * size: a mark is then found where it is now (#270).
     */
    struct LaidOut {
        render::Camera camera;
        QSize size;
        double scale = 0, pixels = 0; ///< Of the interface, and device pixels to a pixel.
        bool operator==(const LaidOut &) const = default;
    };
    LaidOut laidOutNow() const;
    /** Lays the marks out again when the view is no longer what they were laid out for. */
    void keepUp();
    void addSizes(const SketchSight &sight);
    /** Leaves out what is too small on screen, or finds no room, and places the others (R-SKT-046 C1, C4, C5). */
    void giveWay(render::View &view, const SketchSight &sight);
    /** Whether the marks of a row stay whatever the zoom: those of a rule that fights or is lit, or of a shape that is held (C5). */
    bool isKept(const SketchRow &row) const;
    void addSize(const SketchRow &row, const DimensionShape &shape, const SketchSight &sight, DimensionRoom &room);
    void drawSizes(render::View &view, const ViewColours &colours) const;
    SketchSign::Tone toneOf(const SketchRow &row) const;
    bool isShown(const SketchRow &row) const;
    /** Where in the sketch the marks of a row stand. */
    std::vector<render::Vec2> placesOf(const SketchRow &row) const;
    /**
     * An equal set whose radius or diameter is given once (R-SKT-032 C8): its letter stands at the centre of the arc that is measured, and
     * its other members have a tag; a drawing writes "2X R30" instead.
     */
    struct Group {
        QString size, equal; ///< The rows.
        QString member;      ///< The shape that the size measures.
        QString letter;
        int count = 0;
        QStringList others = {}; ///< Of a group of corners: its other arcs, which have the tags (R-SKT-035 C8).
    };
    void findGroups();
    /** The group of a size or of an equal set; null when it is in none. */
    const Group *groupOf(const QString &row) const;

    SketchRules &m_rules;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    MarkFilter m_filter = MarkFilter::All;
    DimensionStyle m_style = DimensionStyle::Guided;
    std::vector<Mark> m_marks;
    std::vector<Size> m_sizes;
    std::vector<Group> m_groups;
    QString m_dragged; ///< The dimension whose label is being dragged,
    render::Vec2 m_place; ///< and where that is.
    QString m_pressed;
    bool m_active = false;
    std::optional<LaidOut> m_laidOut;
    QString m_hovered; ///< The rule whose mark the pointer is on, which this lit.
    std::function<bool(const QString &)> m_isHeld;
    MarkRoom m_room;
    QSet<QString> m_gone; ///< The dimensions that are left out.
    int m_hidden = 0, m_told = 0;
};
