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
class Viewport;

/**
 * The sizes in the view as places of parameters, SCR-SKETCH-04: resting on one that has a name shows where else the name is used, a
 * right-click offers to make a parameter of it or to use one, and a double-click changes it. Several sizes, chosen with Shift, can get
 * one parameter together. Typing on the size itself, its place and whether it only measures come with the dimensions (R-SKT-029).
 */
class SketchSizes : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Works in a view. All of these must live longer. */
    SketchSizes(Project &project, SketchRules &rules, SketchMarks &marks, SketchPicks &picks, Viewport &viewport, QObject *parent);
    /** Takes the popup away with it. */
    ~SketchSizes() override;

    /** Whether the pointer is for this now. */
    void setActive(bool active);

    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;
    bool key(QKeyEvent &event) override;

signals:
    void said(const QString &note);

private:
    const SketchRow *sizeAt(const QPointF &at) const;
    QRect placeOf(const QString &rule) const;
    void showHover();
    void openMenu(const QString &rule, const QRect &place, const QPoint &at);
    void offerParameters(QMenu &menu, const QList<SketchRow> &sizes, const QRect &place);
    void change(const QString &rule, const QRect &place);
    void changeOnly(const QString &rule, const QRect &place);
    void makeParameter(const QList<SketchRow> &sizes, const QRect &place);
    void use(const QList<SketchRow> &sizes, const QString &name, const QString &parameter);

    Project &m_project;
    SketchRules &m_rules;
    SketchMarks &m_marks;
    SketchPicks &m_picks;
    Viewport &m_viewport;
    QPointer<UsesPopup> m_popup;
    QString m_rested, m_pressed; ///< The sizes that the pointer rests on and that was pressed.
    bool m_active = false;
};
