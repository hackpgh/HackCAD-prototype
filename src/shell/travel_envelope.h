/**
 * @file
 * The travel boxes of the machines in the project (R-LIB-012, SCR-LIB-02 E9).
 */
#pragma once

#include "latest_job.h"
#include "model_tree.h"
#include "view_layer.h"

#include <hackcad/hc_api.h>

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QTimer>

#include <memory>
#include <optional>

class Project;
class Viewport;
class WorkspaceSwitch;
struct ModeHost;

namespace render {
class Body;
struct Image;
}

/**
 * Draws where each machine moves as a see-through box with dashed edges, on the Model tab, unless Travel envelope is off in the menu of
 * the machine; it is on for a new one (C3). Names the bodies that reach into a box above it and in the tree (C4). The core finds them
 * beside the window, after each rebuild; until then the last answer stays.
 */
class TravelEnvelope : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Adds itself to the view of the host, and follows the tree. */
    explicit TravelEnvelope(const ModeHost &host);
    ~TravelEnvelope() override;

    /** A machine in the project. */
    struct Machine {
        QString step, name;
        QStringList inside;                             ///< The names of the bodies that reach into its travel box.
        render::Vec3 low, high;                         ///< The outside of the travel box along the axes of the project.
        std::shared_ptr<const render::Body> box, edges; ///< The sides, and the edges as dashes.
        std::shared_ptr<render::Image> label;           ///< What is inside, for the pixels of the view it was made for.
    };
    /** The machines, as read last. */
    const QList<Machine> &machines() const { return m_machines; }
    /** Whether the box of a machine is drawn. */
    bool isShown(const QString &step) const { return !m_off.contains(step); }
    /** Shows or hides the box of a machine. */
    void show(const QString &step, bool shown);
    /** Whether the answer for the model as it is now is still to come. */
    bool isReading() const { return m_later.isActive() || m_reading.isRunning(); }

    void draw(render::View &view, const ViewColours &colours) override;

private:
    struct Asked {
        std::shared_ptr<hc_apart> apart;
    };

    void read();
    void take(const QByteArray &answer);
    void tellTree();

    Project &m_project;
    Viewport &m_viewport;
    ModelTree &m_tree;
    WorkspaceSwitch &m_workspaces;
    QTimer m_later;
    QList<Machine> m_machines;
    QSet<QString> m_off; ///< The machines whose Travel envelope is off.
    double m_ratio = 0;
    LatestJob<Asked, std::optional<QByteArray>> m_reading; // last: its thread ends before the rest goes
};
