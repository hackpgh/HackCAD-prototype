/**
 * @file
 * The Assembly workspace (SCR-ASM-01): the placed parts in the view, their tree, their toolbar and their properties.
 */
#pragma once

#include "file_saving.h"
#include "latest_job.h"
#include "status_block.h"
#include "workspace_mode.h"

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>

#include <memory>

struct hc_export;
class AssemblyBar;
class AssemblyPicks;
class AssemblyProperties;
class AssemblyTree;
class AssemblyWork;
class BeltMode;
class BillDialog;
class ExplodeMode;
class GearMode;
class LiftChecks;
class LiftMode;
class LinkMode;
class MakeItMove;
class MateKeeping;
class MateMode;
class MateOffers;
class MateRows;
class ModelTree;
class MotionMode;
class PlacementMarks;
class PositionMode;
class SnapMode;

/** Shows the assembly while its tab is chosen, and the parts of the project again afterwards. */
class AssemblyMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Builds the workspace into the host; after StatusBlock, where it reports what is simplified and what is missing. */
    explicit AssemblyMode(const ModeHost &host);
    ~AssemblyMode() override;

    /** What stands in the assembly, and what is chosen. */
    AssemblyWork &work() const { return *m_work; }
    /** What keeps the joints true. */
    MateKeeping &keeping() const { return *m_keeping; }
    /** The panel "Joint" and its picks in the view. */
    MateMode &mates() const { return *m_mates; }
    /** The panel that pulls the assembly apart and checks it. */
    ExplodeMode &explode() const { return *m_explode; }
    /** The panel of links and motors. */
    LinkMode &links() const { return *m_links; }
    /** The panel that makes and changes a pair of gears. */
    GearMode &gears() const { return *m_gears; }
    /** The panel that lays a belt round pulleys. */
    BeltMode &belts() const { return *m_belts; }
    /** The panel of a motor at the end of a rail. */
    SnapMode &snap() const { return *m_snap; }
    /** The panel that positions parts by rules. */
    PositionMode &position() const { return *m_position; }
    /** Whether the springs of the lift mechanisms match what they lift. */
    LiftChecks &checks() const { return *m_checks; }
    /** The panel of a lift mechanism. */
    LiftMode &lifts() const { return *m_lifts; }
    /** The panel that moves the joints and looks for collisions. */
    MotionMode &motion() const { return *m_motion; }
    /** What the view draws of how firmly the parts are placed. */
    PlacementMarks &marks() const { return *m_marks; }
    /** The joints offered for a dropped library part. */
    MateOffers &offers() const { return *m_offers; }
    /** What brings a part from Model to its joint. */
    MakeItMove &makeItMove() const { return *m_makeItMove; }
    /** Places a part of the library, given what insert_part would get; false when the core refuses, and the project has the reason. */
    bool place(const QJsonObject &libraryPart);
    /** Opens the bill of materials; it goes away when it is closed. */
    BillDialog *showBill();
    /** Asks for a place and saves the assembly there as a STEP file; it is made beside the window. */
    void saveStep();
    /** Whether that file is being made. */
    bool isSaving() const { return m_saving.isRunning(); }
    /** Asks for the file in another way, for the tests. */
    void setAskFile(FileSaving::AskFile ask) { m_askFile = std::move(ask); }

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return isOpen() && !m_said.isEmpty(); }
    std::optional<ModeStatus> status() const override;
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    QWidget *bar() const override;
    bool isOpen() const override;
    bool wantsEscape() const override;
    void escape() override;
    QList<SearchEntry> searchEntries() const override;
    bool useEntry(const QString &entry) override;

private:
    /** An export that is being made: what was taken from the project, and the name of the project. */
    struct Taken {
        std::shared_ptr<hc_export> bodies;
        QString project;
    };
    /** What became of it. */
    struct Made {
        QByteArray file;
        QString problem;
    };

    void show(bool isShown);
    void joinGears();
    void joinBelts();
    void joinPosition();
    void joinLifts(const MateRows &joints);
    void joinMotion();
    void closeOthers(const QObject *kept);
    void showCovered();
    void save(const Made &made);
    static Made makeStep(const Taken &taken, const JobToken &token);
    QList<StatusBlock::Count> counts() const;

    ModeHost m_host;
    AssemblyWork *m_work;
    AssemblyPicks *m_picks;
    MateKeeping *m_keeping;
    MateMode *m_mates;
    ExplodeMode *m_explode;
    LinkMode *m_links;
    GearMode *m_gears;
    BeltMode *m_belts;
    SnapMode *m_snap;
    PlacementMarks *m_marks;
    PositionMode *m_position;
    LiftChecks *m_checks;
    LiftMode *m_lifts;
    MotionMode *m_motion;
    MateOffers *m_offers;
    MakeItMove *m_makeItMove;
    QPointer<AssemblyBar> m_bar;
    QPointer<ModelTree> m_tabs;
    QPointer<AssemblyTree> m_tree;
    QPointer<AssemblyProperties> m_properties;
    QPointer<QWidget> m_tabBefore; ///< The tab that Model showed.
    QString m_said;                ///< Why the last thing could not be done.
    QString m_saved;               ///< What became of the file.
    FileSaving::AskFile m_askFile;
    LatestJob<Taken, Made> m_saving; ///< Last, so that it ends first.
};
