/**
 * @file
 * The tool Test fit (SCR-WOOD-04): gaps and overlaps of the joints with their repair, and the build order in an exploded view.
 */
#pragma once

#include "apart_reader.h"
#include "exploded_view.h"
#include "fit_places.h"
#include "view_layer.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QObject>
#include <QString>

#include <optional>

class FitTest;
class TestFitPanel;

/**
 * The tool changes the model only by "Fix fit" and by a new order; pulling the parts apart moves copies in the view (R-WOOD-012 C6).
 * The places are outlined while the parts are together, as they are where the model has them.
 */
class TestFitMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool work; `test` gives what was found and must live longer. */
    TestFitMode(const ModeHost &host, FitTest &test);

    bool isOn() const { return m_on; }
    TestFitPanel &panel() const { return *m_panel; }
    ExplodedView &exploded() const { return *m_exploded; }
    /** Whether the steps are those of the model as it is now. */
    bool isCurrent() const { return m_isCurrent; }
    /** Puts the parts together, and moves the view so that a place fills a good part of it (C6). */
    void showPlace(const FitPlace &place);

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return m_on; }
    std::optional<QString> properties() const override;
    bool wantsEscape() const override { return m_on; }
    void escape() override { endTool(); }
    void projectStarted() override { endTool(); }
    void workspaceLeft() override { endTool(); }

    void draw(render::View &view, const ViewColours &colours) override;
    bool key(QKeyEvent &event) override;

private:
    void start();
    void end();
    void endTool();
    void changed();
    void readOrder();
    void takeOrder(const QJsonObject &answer);
    void showFound();
    void showMoved();
    void makeRoom();
    void moveRow(int from, int to);

    ModeHost m_host;
    Viewport &m_viewport;
    FitTest &m_test;
    TestFitPanel *m_panel; ///< In the properties, which own it.
    ExplodedView *m_exploded;
    FitMarks m_marks;
    bool m_on = false, m_opened = false, m_isCurrent = false;
    int m_said = -1; ///< The step that was told last.
    std::optional<Viewport::Place> m_before; ///< Where the view was when the tool started.
    ApartReader m_reader;
};
