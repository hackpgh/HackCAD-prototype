/**
 * @file
 * What is shown and chosen in the assembly, and what is done with it (R-ASM-001, R-ASM-002, R-ASM-003, SCR-ASM-01).
 */
#pragma once

#include "apart_reader.h"
#include "assembly_links.h"
#include "assembly_list.h"
#include "assembly_mates.h"
#include "assembly_scene.h"
#include "latest_job.h"
#include "placement_list.h"

#include <QJsonObject>
#include <QObject>
#include <QSet>
#include <QStringList>

#include <memory>
#include <optional>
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
    /** The joints between the parts; read only while Assembly is shown. */
    const MateList &mates() const { return m_mates; }
    /** The links between joints and the motors; read only while Assembly is shown. */
    const LinkList &links() const { return m_links; }
    /** The rules that position parts, and how firmly those of the open sub-assembly are placed; read only while Assembly is shown. */
    const PlacementList &placements() const { return m_placements; }
    /**
     * Whether the view and the tree show how firmly parts are placed: while parts are positioned, and afterwards in a sub-assembly where a
     * rule positions one. An assembly that was only put together by hand stays as plain as it was.
     */
    bool showsFirmness() const { return m_isShown && (m_isPositioning || m_placements.isIn(m_level)); }
    /** The panel that positions parts opened or closed. */
    void setPositioning(bool isPositioning);
    /** The two parts of a joint as a list shows them, such as "Slide on Rail". */
    QString pairOf(const MateList::Mate &mate) const;
    /** The joint that lets the chosen one move, also through parts that are fixed to it; null when it is not joined or more than one is chosen. */
    const MateList::Mate *leading() const;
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
    /** Opens the sub-assembly with this ID where it stands, the first one of several; nothing when it is open. */
    void openParent(const QString &group);
    /** Goes one sub-assembly out, which is chosen then. */
    void closeGroup();
    /** Draws nothing simplified while faces and edges are picked, as a simplified part has others. */
    void setExact(bool isExact);
    /** The tree shows what these sub-assemblies have in them. */
    void setUnfolded(const QSet<QString> &paths);

    /** Runs a command; false when the core refuses, and said() has the reason. Those with the same group are one step of undo. */
    bool run(const QString &type, const QJsonObject &args, const QString &group = {});
    /** Places a part or a sub-assembly to the right of what is there, in the open sub-assembly, and chooses it. */
    bool insert(QJsonObject source);
    /** Places it at a place in the project, as a step of undo with all others of the group. */
    bool insert(QJsonObject source, const render::Placement &place, const QString &group = {});
    /**
     * Places a part of the project where it stands in Model, and in an assembly with nothing in it every other part before it, as the
     * first one placed stays still; one step of undo. Without a part it places all of them, but only into an empty assembly.
     */
    bool placeAll(const QString &part = {});
    /**
     * Moves the chosen ones by a way in the project, as far as their joints allow (R-ASM-005 C8). `grip` is where the pointer took them:
     * a joined part follows with this point alone, so that it can turn.
     */
    bool moveBy(const render::Vec3 &way, const std::optional<render::Vec3> &grip = {}, const QString &group = {});
    /**
     * Shows the chosen ones as if they were moved so far; nothing is changed. Joined parts are worked out beside the window and follow
     * a moment later, always with the newest way.
     */
    void preview(const render::Vec3 &way, const std::optional<render::Vec3> &grip = {});
    /** Shows instances elsewhere for now, by ID and each in its parent; none shows all as they stand. */
    void showElsewhere(const QHash<QString, render::Placement> &moved);
    /** Where instances stand in an answer of the view `mate_preview`. */
    static QHash<QString, render::Placement> placedIn(const QJsonObject &answer);
    /** Hides the chosen ones or shows them again, as one step of undo. */
    bool hide(bool isHidden);
    /** Takes the chosen ones out of the assembly; asks first as mayRemoveMates() for the joints that go with them. */
    bool remove();
    /** Asks when others are linked to the interface sketches of these joints, which go with them (R-SKT-044 C5); false for Cancel. */
    bool mayRemoveMates(const QStringList &mates) const;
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
    /** The scene is another, as parts moved or others are seen. */
    void drawn();
    /** Other sub-assemblies are simplified, parts are missing, or others are shown as placed or free. */
    void stateChanged();
    /** Why something could not be done; empty when the last thing could. */
    void said(const QString &why);

private:
    using Bodies = std::vector<std::shared_ptr<const render::Body>>;

    void read();
    void readPlacements();
    void show();
    void showChoice();
    void follow();
    void prepare();
    void draw();
    void ask();
    void stopPreview();
    QJsonObject motion(const render::Vec3 &way, const std::optional<render::Vec3> &grip) const;
    QSet<QString> idle() const;
    QStringList matesWith(const QStringList &instances) const;
    QStringList known(const QStringList &paths) const;
    bool chooseNew(const QString &type, const QJsonObject &args, const QString &group = {});

    Project &m_project;
    Selection &m_selection;
    Viewport &m_view;
    AssemblyList m_list;
    MateList m_mates;
    LinkList m_links;
    PlacementList m_placements;
    render::Scene m_scene;
    assembly_scene::Look m_look;
    QString m_open;
    QString m_level; ///< The sub-assembly that m_placements was read for.
    QStringList m_chosen;
    QSet<QString> m_unfolded, m_simplified;
    bool m_isShown = false, m_isExact = false, m_isPositioning = false;
    bool m_isTelling = false; ///< While the selection of the project is set from here.
    std::optional<QJsonObject> m_wanted; ///< The newest drag of joined parts, while an earlier one is worked out.
    ApartReader m_pull;                  ///< These two last, so that they end first.
    LatestJob<Bodies, bool> m_levels;
};
