/**
 * @file
 * What is shown and chosen in the assembly, and what is done with it (R-ASM-001, R-ASM-002, R-ASM-003, SCR-ASM-01).
 */
#pragma once

#include "assembly_list.h"
#include "assembly_scene.h"
#include "latest_job.h"

#include <QJsonObject>
#include <QObject>
#include <QSet>
#include <QStringList>

#include <memory>
#include <vector>

class Project;
class Selection;
class Viewport;

/**
 * The assembly in the window, which the 3D view, the tree, the bar and the properties share. While Assembly is shown it puts the
 * instances into the view instead of the bodies of the project, keeps which sub-assembly is open and which instances are chosen, and
 * draws folded sub-assemblies that nobody works on with lighter meshes, which it makes in the background (R-ASM-003 C4).
 *
 * What is chosen always belongs to one sub-assembly, so that it can be moved and grouped together.
 */
class AssemblyWork : public QObject {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    AssemblyWork(Project &project, Selection &selection, Viewport &view, QObject *parent = nullptr);
    ~AssemblyWork() override;

    /** Whether Assembly is shown. */
    bool isShown() const { return m_isShown; }
    /** Puts the assembly into the view, or the project back. */
    void setShown(bool shown);

    /** What stands in the assembly. */
    const AssemblyList &list() const { return m_list; }
    /** What is drawn. */
    const render::Scene &scene() const { return m_scene; }
    /** The path of the sub-assembly that is open; empty for the assembly of the project. */
    const QString &open() const { return m_open; }
    /** The paths of the chosen instances, all in the same sub-assembly. */
    const QStringList &chosen() const { return m_chosen; }
    /** The sub-assembly that the chosen ones are in, by its path; the open one while none is chosen. */
    QString place() const { return m_chosen.isEmpty() ? m_open : AssemblyList::parentOf(m_chosen.first()); }
    /** The folded sub-assemblies that are drawn simplified, by path. */
    const QSet<QString> &simplified() const { return m_simplified; }
    /** The paths of the parts whose source is missing. */
    QStringList missing() const;
    /** Whether the lighter meshes are still being made. */
    bool isPreparing() const { return m_levels.isRunning(); }

    /** Chooses these and nothing else; of those in different sub-assemblies, the ones beside the last. */
    void choose(const QStringList &paths);
    /** Adds one, or takes it out when it is chosen; one from another sub-assembly is chosen alone. */
    void toggle(const QString &path);
    /** Opens a sub-assembly in place (R-ASM-002 C7); the empty path is the assembly of the project. */
    void openGroup(const QString &path);
    /** Goes one sub-assembly out, which is chosen then. */
    void closeGroup();
    /** The tree shows what these sub-assemblies have in them. */
    void setUnfolded(const QSet<QString> &paths);

    /** Runs a command; false when the core refuses, and said() has the reason. Those with the same group are one step of undo. */
    bool run(const QString &type, const QJsonObject &args, const QString &group = {});
    /** Places a part or a sub-assembly to the right of what is there, in the open sub-assembly, and chooses it. */
    bool insert(QJsonObject source);
    /** Moves the chosen ones by a way in the project. */
    bool moveBy(const render::Vec3 &way, const QString &group = {});
    /** Shows the chosen ones as if they were moved so far; nothing is changed. */
    void preview(const render::Vec3 &way);
    /** Hides the chosen ones or shows them again, as one step of undo. */
    bool hide(bool isHidden);
    /** Takes the chosen ones out of the assembly. */
    bool remove();
    /** Makes a sub-assembly of the chosen ones, or an empty one, with a name that is free, and chooses it. */
    bool group();
    /** Puts the parts of the chosen sub-assembly in its place (R-ASM-002 C6). */
    bool dissolve();
    /** Whether the chosen one is a single sub-assembly. */
    bool choseGroup() const;

signals:
    /** What stands in the assembly is different. */
    void listChanged();
    /** Another one is chosen or open. */
    void choiceChanged();
    /** Other sub-assemblies are simplified, or parts are missing. */
    void stateChanged();
    /** Why something could not be done; empty when the last thing could. */
    void said(const QString &why);

private:
    using Bodies = std::vector<std::shared_ptr<const render::Body>>;

    void read();
    void show();
    void showChoice();
    void follow();
    void prepare();
    QSet<QString> idle() const;
    QStringList known(const QStringList &paths) const;
    bool chooseNew(const QString &type, const QJsonObject &args);

    Project &m_project;
    Selection &m_selection;
    Viewport &m_view;
    AssemblyList m_list;
    render::Scene m_scene;
    assembly_scene::Look m_look;
    QString m_open;
    QStringList m_chosen;
    QSet<QString> m_unfolded, m_simplified;
    bool m_isShown = false;
    bool m_isTelling = false; ///< While the selection of the project is set from here.
    LatestJob<Bodies, bool> m_levels; ///< Last, so that it ends first.
};
