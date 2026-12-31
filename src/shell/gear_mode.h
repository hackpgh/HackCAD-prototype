/**
 * @file
 * Making a pair of gears, and changing one (R-MOT-003, R-MOT-004, DLG-MOTION-01).
 */
#pragma once

#include "apart_reader.h"
#include "assembly_tool.h"
#include "gear_panel.h"
#include "placement.h"
#include "scene.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QPointF>
#include <QPolygonF>
#include <QString>

#include <array>
#include <optional>

/**
 * Shows the panel of a pair of gears and the outlines of both where they would stand. A click picks the face that they stand on, or the
 * two shafts that they sit on; the pinion can be dragged round the large gear, at the distance that their teeth need. Nothing in the
 * project changes before OK, but for the pinion of a pair that is there: it is moved when the pointer lets go of it.
 */
class GearMode : public AssemblyTool {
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
    bool accept() override;
    /** Whether the core is still working out the pair. */
    bool isTrying() const { return m_trial.isRunning(); }

    /** The middles of the pinion and of the large gear in the project, on top of them, as they are drawn; none while none are. */
    std::optional<std::array<render::Vec3, 2>> middles() const;
    /** The outlines as they are drawn, in the axes of the large gear: the pinion and the large gear. */
    std::array<QPolygonF, 2> outlines() const;

    std::optional<QString> hint() const override;
    std::optional<QString> name() const override;
    void escape() override;

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool click(const QPointF &at) override;
    // The pinion on its way round the large gear.
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;

signals:
    /** A pair was made or changed. */
    void made(const QString &link);

private:
    enum class Shows { newPair, pair };
    /** The pinion on its way round the large gear. */
    struct Drag {
        double at = 0;      ///< The angle of the pointer, in degrees.
        double by = 0;      ///< How far it went, in degrees.
        bool isHeld = true; ///< False once it is let go, until the core has worked out the teeth there.
    };

    void begin(Shows shows);
    void tryIt() override;
    void follow() override;
    void forget() override;
    void show(const QJsonObject &plan);
    void take(const QPointF &at);
    void bring(double by);
    bool canDrag() const;
    double top() const;
    render::Placement place() const;
    std::optional<QPointF> onTop(const QPointF &at) const;
    QJsonObject arguments() const;

    GearPanel *m_panel;
    Shows m_shows = Shows::newPair;
    QString m_link; ///< The pair that is changed.
    std::optional<double> m_direction; ///< Where the pinion of a new pair was dragged to.
    std::optional<render::Item> m_hovered;
    QJsonObject m_plan;
    std::array<QPolygonF, 2> m_outlines;
    std::optional<Drag> m_drag;
    ApartReader m_trial; ///< Last, so that it ends first.
};
