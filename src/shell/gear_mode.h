/**
 * @file
 * Making a pair of gears, and changing one (R-MOT-003, R-MOT-004, DLG-MOTION-01).
 */
#pragma once

#include "apart_reader.h"
#include "gear_panel.h"
#include "placement.h"
#include "scene.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QPolygonF>
#include <QString>

#include <array>
#include <functional>
#include <optional>

class AssemblyWork;
class Project;
class Viewport;

/**
 * Shows the panel of a pair of gears and the outlines of both where they would stand. A click picks the face that they stand on, or the
 * two shafts that they sit on; the pinion can be dragged round the large gear, at the distance that their teeth need. Nothing in the
 * project changes before OK, but for the pinion of a pair that is there: it is moved when the pointer lets go of it.
 */
class GearMode : public QObject, public PanelMode, public ViewLayer {
    Q_OBJECT
public:
    /** Builds its panel into the host; `work` must live longer. */
    GearMode(const ModeHost &host, AssemblyWork &work, QObject *parent);
    ~GearMode() override;

    GearPanel &panel() const { return *m_panel; }
    /** Opens the panel for a new pair in the open sub-assembly. */
    void open();
    /** Opens the panel for the pair of a link; nothing when that has none. */
    void edit(const QString &link);
    /** Closes the panel without a change. */
    void close();
    /** Makes or changes the pair, and closes; false when it cannot be, which the panel then says. */
    bool accept();
    bool isInUse() const override { return m_shows != Shows::nothing; }
    /** Whether the core is still working out the pair. */
    bool isTrying() const { return m_trial.isRunning(); }

    /** The middles of the pinion and of the large gear in the project, on top of them, as they are drawn; none while none are. */
    std::optional<std::array<render::Vec3, 2>> middles() const;
    /** The outlines as they are drawn, in the axes of the large gear: the pinion and the large gear. */
    std::array<QPolygonF, 2> outlines() const;

    std::optional<QString> hint() const override;
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    void escape() override;

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool click(const QPointF &at) override;
    bool box(const render::Rectangle &, bool) override { return isShown(); }
    bool key(QKeyEvent &event) override;
    // The pinion on its way round the large gear.
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;

signals:
    /** The panel opened or closed. */
    void openChanged();
    /** A pair was made or changed. */
    void made(const QString &link);

private:
    enum class Shows { nothing, newPair, pair };
    /** The pinion on its way round the large gear. */
    struct Drag {
        double at = 0;      ///< The angle of the pointer, in degrees.
        double by = 0;      ///< How far it went, in degrees.
        bool isHeld = true; ///< False once it is let go, until the core has worked out the teeth there.
    };

    void begin(Shows shows);
    void tryIt();
    void show(const QJsonObject &plan);
    void follow();
    void take(const QPointF &at);
    void bring(double by);
    bool canDrag() const;
    double top() const;
    render::Placement place() const;
    std::optional<QPointF> onTop(const QPointF &at) const;
    QJsonObject arguments() const;

    Project &m_project;
    AssemblyWork &m_work;
    Viewport &m_view;
    GearPanel *m_panel;
    std::function<bool(bool)> m_openProperties;
    Shows m_shows = Shows::nothing;
    bool m_opened = false; ///< Whether it opened the properties over a narrow window.
    QString m_link, m_place; ///< The pair that is changed, and the sub-assembly that was open.
    std::optional<double> m_direction; ///< Where the pinion of a new pair was dragged to.
    std::optional<render::Item> m_hovered;
    QJsonObject m_plan;
    std::array<QPolygonF, 2> m_outlines;
    std::optional<Drag> m_drag;
    ApartReader m_trial; ///< Last, so that it ends first.
};
