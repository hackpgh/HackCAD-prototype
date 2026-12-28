/**
 * @file
 * What can be done with the sizes of a sketch and their parameters.
 */
#pragma once

#include "sketch_rules.h"
#include "view_layer.h"

#include <QObject>
#include <QPoint>
#include <QPointF>
#include <QPointer>
#include <QRect>
#include <QString>

#include <optional>

class Project;
class QMenu;
class SketchMarks;
class SketchPicks;
class UsesPopup;
class ValueInPlace;
class Viewport;
struct ValueToChange;

/**
 * The sizes in the view as places of parameters, SCR-SKETCH-04: resting on one that has a name shows where else the name is used, a
 * right-click offers to make a parameter of it or to use one, and a double-click changes it. Several sizes, chosen with Shift, can get
 * one parameter together. A value is typed on the label itself, and a drag puts the label somewhere else. Tab goes from label to label,
 * F2 types, Alt with an arrow key moves the label and the menu key opens the menu.
 */
class SketchSizes : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Works in a view. All of these must live longer. */
    SketchSizes(Project &project, SketchRules &rules, SketchMarks &marks, SketchPicks &picks, ValueInPlace &field, Viewport &viewport, QObject *parent);
    /** Takes the popup away with it. */
    ~SketchSizes() override;

    /** Whether the pointer is for this now. */
    void setActive(bool active);
    /** Leaves a label where it was before it was dragged; false when none is. */
    bool cancelDrag();

    void draw(render::View &view, const ViewColours &colours) override;

    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;
    bool key(QKeyEvent &event) override;

signals:
    void said(const QString &note);
    /** Tolerance… was chosen for a size (R-MACH-002). */
    void toleranceWanted(const QString &sketch, const QString &rule);

private:
    const SketchRow *sizeAt(const QPointF &at) const;
    QRect boxOf(const QString &rule) const;
    QRect placeOf(const QString &rule) const;
    std::optional<render::Vec2> under(const QPointF &at) const;
    void showHover();
    void openMenu(const QString &rule, const QRect &place, const QPoint &at);
    void offerParameters(QMenu &menu, const QList<SketchRow> &sizes, const QRect &place);
    void change(const QString &rule);
    void changeOnly(const QString &rule);
    void changeParameterOf(const QString &rule, const QString &name);
    void type(const QString &rule, const ValueToChange &value);
    bool step(int by);
    void say(const QString &rule);
    bool nudge(const QString &rule, int key);
    void makeParameter(const QList<SketchRow> &sizes, const QRect &place);
    void use(const QList<SketchRow> &sizes, const QString &name, const QString &parameter);

    Project &m_project;
    SketchRules &m_rules;
    SketchMarks &m_marks;
    SketchPicks &m_picks;
    ValueInPlace &m_field;
    Viewport &m_viewport;
    QPointer<UsesPopup> m_popup;
    QString m_rested, m_pressed; ///< The sizes that the pointer rests on and that was pressed.
    QString m_edited;            ///< The size whose value is being typed.
    QPointF m_from;              ///< Where a label was pressed,
    QPointF m_grip;              ///< and how far from its middle.
    bool m_opens = false;        ///< The press is the second one of a double-click.
    std::optional<render::Vec2> m_moved; ///< Where the label has been dragged to.
    bool m_active = false;
};
