/**
 * @file
 * The corners of the selected shape of a sketch: their groups, what can be done with them, and their badges in the view.
 */
#pragma once

#include "project.h"
#include "sketch_canvas.h"
#include "vec.h"
#include "view_layer.h"
#include "viewport.h"

#include <QColor>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QStringList>

#include <optional>

struct NewParameter;
class QPainter;
class SketchPicks;

/** The colour of a group of corners: A blue, B green, then orange, purple, brown and red, round again (R-SKT-035 C7). */
QColor cornerColour(const QString &letter);

/** Paints the badge of a corner into a box: the letter in a disc of its group's colour, red when it does not fit, ringed when chosen. */
void paintCornerBadge(QPainter &painter, const QRectF &box, const QString &letter, bool chosen, bool wrong);

/** The corners of one shape as the core reads them (the view `sketch_corners`). */
struct CornersState {
    /** `none` when no shape with corners is selected, `open` for an outline that is not closed, `closed` with corners. */
    QString outline = QStringLiteral("none");
    struct Corner {
        QString name;   ///< Such as "top right", as the core says it.
        QString letter; ///< Of its group.
        double value = 0; ///< Its radius or chamfer in millimetres; 0 when it is sharp.
        render::Vec2 point; ///< Where the sides meet, in the sketch.
    };
    struct Group {
        QString letter, finish, where; ///< `round`, `chamfer` or `sharp`; where its corners are, such as "top".
        QString formula;               ///< What gives its size, as it is typed; empty when it has none.
        QString error;                 ///< "Largest that fits: 40" when a later change left too little room (R-SKT-036 C5).
        double value = 0, largest = 0;
        QList<int> corners;
    };
    /** A size that was refused, with what it would have touched (R-SKT-036 C3). */
    struct Refused {
        QString group, error;
        double largest = 0;
        QList<int> corners;
        QStringList sides;
    };
    QList<Corner> corners; ///< Clockwise from the top left one.
    QList<Group> groups;
    QStringList presets; ///< Those that the shape can have.
    std::optional<Refused> refused;

    const Group *group(const QString &letter) const;
};

/**
 * Reads the corners of the shape that is selected in the open sketch and changes them with the command `set_corners`, SCR-SKETCH-03.
 * In the view it puts a badge with the letter of its group beside each corner (E6), which takes the same clicks and drags as the map
 * of the Corners panel: a click chooses a corner, Shift adds one, Alt gives it a group of its own, and a corner that is dropped on
 * the badge of another group joins it.
 */
class SketchCorners : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Works in a view. The project and the picks must live longer. */
    SketchCorners(Project &project, SketchPicks &picks, Viewport &viewport, QObject *parent);

    /** The sketch as it is now, or none; reads the corners again. */
    void setSketch(const std::optional<SketchState> &sketch);
    /** Whether the badges take the pointer: not while a tool is on. */
    void setActive(bool active) { m_active = active; }

    const CornersState &state() const { return m_state; }
    /** The project that the corners are in. */
    Project &project() const { return m_project; }
    /** The corners that were chosen, the first one first. */
    const QList<int> &chosen() const { return m_chosen; }
    /** The preset that the grouping is now, such as `top_bottom`; empty for none of them. */
    QString preset() const;
    /** What a corner is called for a screen reader, such as "Top right corner, group C, 4 mm" (R-SKT-035 C9). */
    QString spoken(int corner) const;
    /** The name of a corner in words, such as "Top right". */
    QString nameOf(int corner) const;
    /** A length with the unit of the project, such as "4 mm". */
    QString lengthText(double length) const;
    /** A length in the units of the project without them, as it would be typed, such as "52.5". */
    QString shown(double length) const;

    /** Selects these lines of the sketch, so that their shape's corners are read. */
    void selectShape(const QStringList &lines);
    /** Chooses a corner, or adds it to those that are chosen, or takes it out again. */
    void choose(int corner, bool also);
    /** Each change returns why the project refused it; empty when it is done. */
    QString usePreset(const QString &preset);
    QString own(int corner);
    QString makeEqual();
    QString moveTo(int corner, const QString &letter);
    QString setFinish(const QString &letter, const QString &finish);
    /**
     * Gives a group a size, from a formula; a size that does not fit is refused and kept in state().refused until the next change.
     * @param finish another one at the same time; empty for the one it has, or round when it is sharp
     */
    QString setSize(const QString &letter, const QString &formula, const QList<NewParameter> &create, const QString &finish = {});

    /** Where the badge of a corner is in the view; only while there are corners and a view. */
    std::optional<QPointF> badgeOf(int corner) const;
    /** The corner whose badge is at a place; nothing for none. */
    std::optional<int> badgeAt(const QPointF &at) const;

    void draw(render::View &view, const ViewColours &colours) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;

signals:
    /** Other corners, groups or chosen ones. */
    void changed();

private:
    void read();
    QString send(QJsonObject args);
    double badgeSize() const;

    Project &m_project;
    SketchPicks &m_picks;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    QString m_entity; ///< The line of the shape that was read.
    CornersState m_state;
    QList<int> m_chosen;
    bool m_active = false;
    std::optional<int> m_pressed; ///< The badge that a press is on,
    std::optional<QPointF> m_from; ///< where it began,
    bool m_dragging = false;        ///< and whether it moved farther than a click does.
    std::optional<QPointF> m_at;    ///< Where the pointer is during a drag.
};
