/**
 * @file
 * Making a belt drive, and changing one (R-MOT-006, DLG-MOTION-02).
 */
#pragma once

#include "apart_reader.h"
#include "assembly_tool.h"
#include "belt_panel.h"
#include "scene.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>

#include <optional>

class LibraryRail;

/**
 * Shows the panel of a belt drive, the way of the belt over everything else, and in red what the belt would run into. Three clicks in the
 * view pick the pulley, the idler and the part that the belt pulls. Nothing in the project changes before OK.
 */
class BeltMode : public AssemblyTool {
    Q_OBJECT
public:
    /** Builds its panel into the host; `work` must live longer. */
    BeltMode(const ModeHost &host, AssemblyWork &work, QObject *parent);
    ~BeltMode() override;

    BeltPanel &panel() const { return *m_panel; }
    /** Opens the panel for a new belt in the open sub-assembly. */
    void open();
    /** Opens the panel for the belt of a link; nothing when that has none. */
    void edit(const QString &link);
    bool accept() override;
    /** Whether the core is still working out the belt. */
    bool isTrying() const { return m_trial.isRunning(); }
    /** What the core worked out last. */
    const QJsonObject &plan() const { return m_plan; }

    std::optional<QString> hint() const override;
    std::optional<QString> name() const override;

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool click(const QPointF &at) override;
    bool press(const QMouseEvent &event, bool twice) override;

signals:
    /** A belt drive was made or changed. */
    void made(const QString &link);

private:
    void tryIt() override;
    void follow() override;
    void forget() override;
    void show(const QJsonObject &plan);
    QString type() const;
    QJsonObject arguments() const;

    BeltPanel *m_panel;
    LibraryRail &m_library;
    QString m_link; ///< The drive that is changed; empty for a new one.
    std::optional<render::Item> m_hovered;
    QJsonObject m_plan;
    ApartReader m_trial; ///< Last, so that it ends first.
};
