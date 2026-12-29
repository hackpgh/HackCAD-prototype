/**
 * @file
 * Placing a library part that is dragged from the rail into the 3D view (R-LIB-013, SCR-LIB-02 E5, S1 to S4, I1, I2).
 */
#pragma once

#include "latest_job.h"
#include "library_details.h"
#include "print_meshes.h"
#include "scene.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QString>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>

class LibraryParts;
class LibraryRail;
class PreviewGhost;
class Project;
class ToolRegister;
class Viewport;
class WorkspaceSwitch;

/**
 * Follows a library part over the model: it stands on the flat face under the pointer, or on the ground plane over nothing (S1). A
 * Footprint shows what it cuts away as a red ghost of the core (E5), renewed after each movement. The drop only leaves the part there:
 * Enter accepts it as one step of undo, a click moves it, Esc takes it off the face and leaves it where it is, a second Esc
 * removes it (I2). Until Enter nothing in the project changes (R-LIB-013 C2).
 */
class LibraryPlacing : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Takes the drops of the view of the host, and joins its list. */
    explicit LibraryPlacing(const ModeHost &host);
    ~LibraryPlacing() override;

    /** Whether a part is over the view, or waits there after its drop. */
    bool isPlacing() const { return !m_args.isEmpty(); }
    /** Whether it was dropped and waits for Enter. */
    bool waits() const { return m_waits; }
    /** Whether it stands on a face of the model, to which it will be joined. */
    bool isSeated() const { return !m_face.isEmpty(); }
    /** The ghost of what a Footprint takes away. */
    const PreviewGhost &ghost() const { return *m_ghost; }
    /** Inserts the part where it is; false when none waits, or with the reason beside it when the core refuses. */
    bool accept();
    /** Takes a part dropped on the Assembly tab: what insert_part would get, its place, and where the pointer is. */
    using Dropped = std::function<void(const QJsonObject &part, const print_meshes::Placement &place, const QPointF &at)>;
    /** Who takes such a part; without it the Assembly tab takes no drops. */
    void setDropped(Dropped dropped) { m_dropped = std::move(dropped); }
    /** Forgets the part; the project was not changed. */
    void cancel();

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return m_waits; }
    bool wantsEscape() const override { return m_waits; }
    void escape() override;
    void projectStarted() override { cancel(); }
    void workspaceLeft() override { cancel(); }

    void draw(render::View &view, const ViewColours &colours) override;
    bool click(const QPointF &at) override;
    bool key(QKeyEvent &event) override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** A part whose shape is to be built. */
    struct Wanted {
        std::shared_ptr<const LibraryParts> parts;
        QString id, size;
    };

    bool canPlace() const;
    bool isInAssembly() const;
    void begin(const LibraryInsertion &insertion);
    void moveTo(const QPointF &at);
    void stand(const render::Vec3 &point, const render::Vec3 &up);
    void preview();
    QString faceName(const render::Item &face);
    QJsonObject command() const;
    void modelChanged();

    Project &m_project;
    ToolRegister &m_tools;
    Viewport &m_viewport;
    LibraryRail &m_library;
    WorkspaceSwitch &m_workspaces;
    Dropped m_dropped;
    PreviewGhost *m_ghost;
    LibraryInsertion m_insertion;
    QJsonObject m_args;           ///< Of insert_part, without a place; empty while no part is placed.
    render::Vec3 m_seat;          ///< The point of the part that stands on a face, in its own coordinates.
    print_meshes::Placement m_at; ///< Where it is.
    QString m_body, m_face;       ///< The body and the name of the face it stands on; empty when it is free.
    bool m_waits = false, m_isAccepting = false;
    std::map<std::pair<std::string, std::uint32_t>, QString> m_names; ///< Of the faces the pointer was on, until the model changes.
    std::shared_ptr<const render::Body> m_shape, m_placed; ///< The part in its own coordinates, and where it is.
    LatestJob<Wanted, std::shared_ptr<const render::Body>> m_building; // last: its thread ends before the rest goes
};
