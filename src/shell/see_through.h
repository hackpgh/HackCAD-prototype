/**
 * @file
 * The parts in front of the selection, which the 3D view draws see-through (R-VIEW-008).
 */
#pragma once

#include "in_front.h"
#include "latest_job.h"
#include "scene.h"

#include <QString>
#include <QStringList>
#include <QWidget>

#include <optional>
#include <set>
#include <string>
#include <vector>

class QLabel;
class Project;
class Selection;
class StatusBlock;
class Viewport;
class WorkspaceModes;
class WorkspaceSwitch;
struct ModeHost;

/**
 * SCR-SHELL-08.E5: says that parts in front are see-through, how many and which. It looks for them beside the window whenever another
 * picture was drawn from elsewhere, of other places or with another selection, in Model and Assembly while the bodies are shaded, and
 * tells the view. In Assembly a part is an instance with all its bodies, in Model it is a body.
 */
class SeeThrough : public QWidget {
    Q_OBJECT
public:
    /** Adds itself to the block, which owns it then. */
    SeeThrough(const ModeHost &host, StatusBlock &block);

    /** How many parts are see-through. */
    int count() const { return int(m_parts.size()); }
    /** Whether a search is under way. */
    bool isLooking() const { return m_job.isRunning(); }

private:
    /** What a search works on. */
    struct Wanted {
        render::Scene scene;
        render::Behind behind;
    };

    void look();
    std::optional<render::Behind> wanted() const;
    static std::set<std::string> find(const Wanted &wanted, const JobToken &token);
    void take(const Wanted &wanted, const std::set<std::string> &found);
    void tell(const std::vector<std::string> &bodies);
    QString nameOf(const std::string &body) const;

    Project &m_project;
    Selection &m_selection;
    Viewport &m_view;
    WorkspaceModes &m_modes;
    WorkspaceSwitch &m_workspaces;
    StatusBlock &m_block;
    QLabel *m_sentence, *m_names;
    QStringList m_parts; ///< The paths of the instances, or the bodies.
    std::optional<Wanted> m_last;       ///< What was looked at last.
    LatestJob<Wanted, std::set<std::string>> m_job; ///< Last, so that it ends first.
};
