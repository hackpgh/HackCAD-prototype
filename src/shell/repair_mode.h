/**
 * @file
 * Repairing a step that could not be built or that lost what it refers to, in the 3D view.
 */
#pragma once

#include "latest_job.h"
#include "project.h"
#include "repair_card.h"
#include "view_layer.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QObject>

#include <QString>

#include <memory>
#include <optional>

class RebuildMode;

/**
 * The error coach, DLG-MODEL-01: the card for the first step that needs somebody, and in the view where the part was that it lost, the
 * candidates for it and the next click that takes another one. Nothing in the project changes until a button or a click says so.
 */
class RepairMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Joins the list of the host. What tells how the steps stand must live longer. */
    RepairMode(const ModeHost &host, RebuildMode &steps);

    /** Opens the card for a step, or for the first one that needs it. Nothing happens when none does. */
    void open(const QString &step = {});
    void close();
    /** Whether the next click in the view takes a face or an edge. */
    bool isPicking() const { return m_picking; }

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return m_picking; }
    bool wantsEscape() const override { return isOpenNow(); }
    void escape() override;
    QList<SearchEntry> searchEntries() const override;
    bool useEntry(const QString &id) override;
    void projectStarted() override { close(); }
    void workspaceLeft() override { close(); }

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;
    bool key(QKeyEvent &event) override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** Lines over the model, in the colour of what is to be checked. */
    struct Marks {
        std::shared_ptr<const render::Body> chosen, others; ///< The outlines of the candidates.
        std::shared_ptr<const render::Body> way;            ///< From where the old one was to the candidate in front.
        std::optional<render::Camera> seenFrom;             ///< The dashes and the cross have a size on the screen.
    };

    bool isOpenNow() const { return !m_card.isHidden(); }
    void refresh();
    void show(const StepToFix &step);
    void pick(bool on);
    void accept();
    void letGo();
    void suppress();
    void edit();
    void fix();
    void askCoach(const StepToFix &step);
    void take(const render::Hit &hit);
    bool replace(const QJsonObject &target);
    std::optional<render::Hit> hitAt(const QPointF &at) const;
    void outline();
    void drawWay(const render::View &view);
    void place();
    void placeLater();

    ModeHost m_host;
    RebuildMode &m_steps;
    Viewport &m_viewport;
    bool m_picking = false;
    std::optional<render::Item> m_lit; ///< What the pointer is on while picking, when it can be taken.
    std::optional<QPointF> m_pressed;
    Marks m_marks;
    RepairCard m_card; ///< In the view, which has not gone yet when this does.

    /** The view `coach` of a failed step, as it was asked for. */
    struct CoachInput {
        QString step;
        std::shared_ptr<hc_apart> apart;
    };
    LatestJob<CoachInput, std::optional<Coach>> m_coach; ///< Last: it waits for its thread before the rest goes.
};
