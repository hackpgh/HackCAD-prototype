/**
 * @file
 * The tool that gives the open sketch its sizes.
 */
#pragma once

#include "dimension_lines.h"
#include "sketch_canvas.h"
#include "sketch_glyphs.h"
#include "sketch_rules.h"
#include "sketch_tool.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QString>

#include <optional>
#include <vector>

class Project;
class SketchMarks;
class SketchPicks;
class ValueInPlace;
class Viewport;

/**
 * The one tool Dimension, SCR-SKETCH-04: somebody clicks a shape, or two, and the place for the label; what was clicked and where the
 * pointer is say which size it is (R-SKT-028). Before that last click the dimension is there as a ghost, for an angle with all four
 * values. Then a field on the label asks for the size. The tool stays on until Esc.
 */
class SketchDimension : public SketchToolObject {
    Q_OBJECT
public:
    /** Works in a view. All of these must live longer. */
    SketchDimension(Project &project, SketchRules &rules, SketchMarks &marks, SketchPicks &picks, ValueInPlace &field, Viewport &viewport, QObject *parent);

    bool has(const QString &tool) const override { return tool == QLatin1String("dimension"); }
    /** It begins with what is selected. */
    bool takesSelection() const override { return true; }
    /** The sizes that are there can be changed until something is clicked for the next one. */
    bool letsSizesChange() const override { return true; }
    void setSketch(const std::optional<SketchState> &sketch) override;
    /** Switches the tool on, with what is selected already; or off when it is on. */
    void use(bool wanted, const QList<SketchItem> &selected = {});
    void use(const QString &, const SketchSelected &selected) override { use(true, selected.items); }
    void switchOff() override { use(false); }
    /** `dimension`; empty when it is off. */
    QString active() const override { return m_on ? QStringLiteral("dimension") : QString(); }
    /** Whether something was clicked for the next dimension. */
    bool hasBegun() const override { return !m_picks.isEmpty(); }
    /** Goes back by one step: the field, what was clicked, the tool. False when it was off. */
    bool escape() override;
    /**
     * Enter in the view: finishes the field on a label, also that of a size that is there while the tool is off; places the dimension
     * where the pointer is, or ends the tool. False when it was for none of these.
     */
    bool enter() override;
    QString hint() const override;
    /** The labels of the ghost as it was drawn last, the one that a click places first. */
    const std::vector<SketchSign> &signs() const { return m_signs; }

    /** Adds the ghost of the dimension and the labels. */
    void draw(render::View &view, const ViewColours &colours) override;
    /** The ghost follows the pointer. */
    void hover(const std::optional<QPointF> &at) override;
    /** Picks what the dimension is of, or places it. */
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;
    /** Keys for the field on a label. */
    bool key(QKeyEvent &event) override;

private:
    struct Pick {
        SketchItem item;
        bool isEdge = false; ///< The edge itself, where it is the side of a slot (R-SKT-030 C3).
        bool isOrigin = false; ///< The point that the sketch counts from (R-SKT-056 C6); then there is no item.
        bool operator==(const Pick &) const = default;
    };
    SketchSight sight() const;
    std::optional<Pick> pickAt(const QPointF &at, bool withEdge) const;
    bool isPoint(const Pick &pick) const;
    std::optional<render::Vec2> spotOf(const Pick &pick) const;
    bool isOriginAt(const QPointF &at) const;
    QJsonObject ask(const QList<Pick> &picks) const;
    void look();
    void showThere();
    void act();
    void take(const Pick &pick);
    void place();
    void askSize();
    void askStation(const Pick &point);
    void clear();
    void end();
    bool isRound() const;
    QString kind() const;
    QString name() const;
    QRect labelBox() const;

    Project &m_project;
    SketchRules &m_rules;
    SketchMarks &m_marks;
    SketchPicks &m_under;
    ValueInPlace &m_field;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    bool m_on = false;
    QList<Pick> m_picks;
    QString m_want;       ///< `angle` or `arc_length` when a key asked for it, `station` after a diameter of a turning profile.
    bool m_other = false; ///< The radius of a circle, or the diameter of an arc.
    std::optional<QPointF> m_pointer, m_pressed;
    Qt::MouseButton m_button = Qt::NoButton;
    bool m_withEdge = false;   ///< Whether the key for the edge of a slot is down.
    std::optional<Pick> m_over; ///< The shape that the pointer is on, when a click would take it.
    std::optional<render::Vec2> m_place; ///< Where the label stands, from the click on.
    QJsonObject m_offer;        ///< What the core would make of it; empty when nothing.
    QString m_hint;             ///< What to click instead.
    std::optional<Pick> m_next; ///< The point of a turning profile that just got its diameter, whose station comes next (SCR-WOOD-06.I2).
    QString m_lit;              ///< The size that is there, which a click would change, lit (R-SKT-049 C1).
    std::vector<SketchSign> m_signs;
};
