/**
 * @file
 * Giving rules to what is selected in a sketch.
 */
#pragma once

#include "project.h"
#include "rule_picker.h"
#include "sketch_canvas.h"
#include "sketch_picks.h"
#include "sketch_rules.h"
#include "viewport.h"
#include "view_layer.h"

#include <QObject>
#include <QPoint>
#include <QPointF>
#include <QPointer>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>

class QKeyEvent;
class QMouseEvent;

/**
 * The ways to a rule, R-SKT-019: Space lists at the pointer what fits the selection, and shows what it would do; the menu Constrain
 * and the keys name one. A right-click on a shape selects it and offers the same.
 */
class SketchConstrain : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Works in a view, for what is selected there. The rules and the picks must live longer. */
    SketchConstrain(Project &project, SketchRules &rules, SketchPicks &picks, Viewport &viewport, QObject *parent);
    /** Takes the list away with it. */
    ~SketchConstrain() override;

    void setSketch(const std::optional<SketchState> &sketch);
    /** Whether Space and the right button are for this now. */
    void setActive(bool active) { m_active = active; }

    /** What can be done with a selection. */
    struct Fits {
        QStringList rules, already; ///< The rules that fit, the best guess first, and those that the shapes keep to already.
    };
    /** Of the selection that there is. */
    Fits fits() const;
    /** Gives the selection a rule, by its ID; says what to select when it does not fit. */
    void use(const QString &rule);
    /** Lists what fits beside a point of the screen. */
    void pickAt(const QPoint &point);

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override { m_at = at; }
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;
    bool key(QKeyEvent &event) override;

signals:
    /** The rule was Construction, which is none. */
    void constructionWanted();
    /** Space with nothing selected. */
    void repeatWanted();
    /** The edge that a projected shape follows is to be another one, or the links of shapes are to end (R-SKT-027). */
    void sourceWanted(const QString &entity);
    void breakWanted(const QStringList &entities);
    void said(const QString &note);
    /** The menu of a right-click is about to open, and others can add to it: `at` is where in the view, `point` where on the screen. */
    void menuOpens(QMenu &menu, const QPointF &at, const QPoint &point);

private:
    void preview(const QString &rule);

    Project &m_project;
    SketchRules &m_rules;
    SketchPicks &m_picks;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    std::optional<QPointF> m_at;
    std::shared_ptr<const render::Body> m_ghost; ///< What the rule in the list would make of the shapes.
    QPointer<RulePicker> m_picker;
    bool m_active = false;
};
