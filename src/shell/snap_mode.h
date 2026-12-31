/**
 * @file
 * A motor beside the end of a rail (R-MOT-007, SCR-MOTION-02.E8).
 */
#pragma once

#include "apart_reader.h"
#include "assembly_tool.h"
#include "print_meshes.h"
#include "snap_panel.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>

#include <array>
#include <optional>

class LibraryRail;

/**
 * Takes a motor that was dropped or dragged close to the end of a rail, and shows it beside that end, with both offsets as dimensions in the
 * view that can be dragged. Nothing in the project changes before OK, but that a dropped motor is there.
 */
class SnapMode : public AssemblyTool {
    Q_OBJECT
public:
    /** Builds its panel into the host; `work` must live longer. */
    SnapMode(const ModeHost &host, AssemblyWork &work, QObject *parent);
    ~SnapMode() override;

    SnapPanel &panel() const { return *m_panel; }
    /** Takes a part of the library dropped at a point of the view; false when it is no motor or no end of a rail is near, and nothing was done. */
    bool drop(const QJsonObject &libraryPart, const print_meshes::Placement &place, const QPointF &at);
    /** Offers the end of a rail near a point of the view to a placed motor, which `path` leads to; false when it is none, or none is near. */
    bool offer(const QString &path, const QPointF &at);
    /** Whether what a path leads to is a motor that can stand at a rail. */
    bool isMotor(const QString &path) const;
    /** Lets the next click pick the rail for a motor. */
    void pickRail(const QString &path);
    bool accept() override;
    /** Whether the core is still working out the place. */
    bool isTrying() const { return m_trial.isRunning(); }
    /** What the core worked out last. */
    const QJsonObject &plan() const { return m_plan; }
    /** Where a dimension can be taken in the view: the offset from the end, and that from the middle of the rail. */
    std::array<QPointF, 2> grips() const;

    std::optional<QString> hint() const override;
    std::optional<QString> name() const override;
    void escape() override;

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool click(const QPointF &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;

private:
    enum Offset { Out, Beside };
    /** An end of a rail. */
    struct End {
        QString rail, name;
    };
    /** A dimension that is dragged: where it was taken, and what it was. */
    struct Drag {
        Offset which;
        QPointF pressed;
        double value;
    };
    /** One dimension: its line in the project, and what it says. */
    struct Dimension {
        render::Vec3 from, to;
        QString words;
    };

    void tryIt() override;
    void follow() override;
    void forget() override;
    void show(const QJsonObject &plan);
    void begin(const QString &motor, const End &end);
    QJsonObject ends() const;
    std::optional<End> endNear(const QPointF &at) const;
    render::Placement place() const;
    std::array<Dimension, 2> dimensions() const;
    QPointF seen(const render::Vec3 &point) const;
    QString pulleyFile() const;
    QJsonObject arguments() const;

    SnapPanel *m_panel;
    LibraryRail &m_library;
    QString m_motor;
    End m_end;
    std::optional<render::Item> m_hovered;
    std::optional<Drag> m_drag;
    QJsonObject m_plan;
    ApartReader m_trial; ///< Last, so that it ends first.
};
