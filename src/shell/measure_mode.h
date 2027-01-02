/**
 * @file
 * Measure, in the 3D view (SCR-SHELL-10, R-VIEW-012): picks a point, an edge or a face, or two, and shows their sizes and what lies between them.
 */
#pragma once

#include "measure_panel.h"
#include "renderer.h"
#include "scene.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QString>

#include <array>
#include <memory>
#include <optional>
#include <utility>

class Viewport;

/**
 * The tool reads the model and changes nothing in it: no step, no unsaved change, nothing in the file (R-VIEW-012 C8). It starts also while a
 * sketch is open, and leaves the sketch and what is half drawn in it as they were when it ends (C10). The view picks as it always does: a point
 * before an edge before a face (SCR-SHELL-10.I2).
 */
class MeasureMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Joins the list of the host; it has to come first, as its Esc wins over that of an open sketch. */
    explicit MeasureMode(const ModeHost &host);

    /** Whether the tool is on. */
    bool isOn() const { return m_on; }
    /** What the panel shows. */
    const MeasureShown &shown() const { return m_panel->shown(); }
    /** The label on the line between the two picks, while one is drawn (E5); empty otherwise. */
    QString lineLabel() const { return m_line ? m_lineLabel : QString(); }
    /** The last thing said to a screen reader (A1). */
    const QString &said() const { return m_said; }

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return m_on; }
    bool hintFades() const override { return m_on; }
    std::optional<bool> hasPicked(const QString &what) const override;
    std::optional<QString> properties() const override;
    bool wantsEscape() const override { return m_on; }
    void escape() override;
    QList<ModeMenuItem> menuItems() const override;
    void projectStarted() override { endTool(); }
    void workspaceLeft() override { endTool(); }

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;
    bool key(QKeyEvent &event) override;

private:
    /** What was clicked: as the view numbers it, where, and the name the core gave it, which follows it through a rebuild. */
    struct Pick {
        render::Item item;
        render::Vec3 at;
        QJsonValue name;
    };

    void start();
    void end();
    void endTool();
    void clear();
    void take(const render::Hit &hit);
    void drop(int pick);
    void measure();
    void show(const QJsonObject &answer);
    std::optional<render::Hit> hitAt(const QPointF &at) const;
    QString pickText(const Pick &pick) const;
    QString length(double millimetres) const;
    QString angle(double degrees) const;
    void say(const QString &words);

    ModeHost m_host;
    Viewport &m_viewport;
    MeasurePanel *m_panel; ///< In the properties, which own it.
    bool m_on = false;
    bool m_opened = false; ///< Whether the properties came over the view for it, in a narrow window.
    std::array<std::optional<Pick>, 2> m_picks; ///< The next click fills the first empty place (E1).
    QString m_problem; ///< Why a pick went, until the next click.
    std::optional<render::Item> m_lit;
    std::optional<QPointF> m_pressed;
    std::optional<std::pair<render::Vec3, render::Vec3>> m_line; ///< Between the two nearest points.
    QString m_lineLabel;
    std::shared_ptr<render::Image> m_label;
    std::pair<QString, double> m_labelFor; ///< The text and the ratio the label was made for.
    QString m_said;
};
