#include "assembly_mode.h"

#include "assembly_bar.h"
#include "assembly_picks.h"
#include "assembly_properties.h"
#include "assembly_tree.h"
#include "assembly_work.h"
#include "belt_mode.h"
#include "bill_dialog.h"
#include "explode_mode.h"
#include "export_job.h"
#include "gear_drive.h"
#include "gear_link_box.h"
#include "gear_mode.h"
#include "interface_mode.h"
#include "library_placing.h"
#include "lift_checks.h"
#include "lift_mode.h"
#include "link_mode.h"
#include "make_it_move.h"
#include "mate_keeping.h"
#include "mate_mode.h"
#include "mate_notice.h"
#include "mate_offers.h"
#include "mate_rows.h"
#include "model_tree.h"
#include "motion_mode.h"
#include "placement_marks.h"
#include "position_mode.h"
#include "project.h"
#include "snap_mode.h"
#include "tool_register.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenu>
#include <QTemporaryDir>

#include <cstddef>
#include <initializer_list>
#include <optional>

using Qt::StringLiterals::operator""_s;

namespace {

/** The most sub-assemblies that the status block names; of more it says how many. */
constexpr int NAMES = 3;

} // namespace

AssemblyMode::AssemblyMode(const ModeHost &host)
    : m_host(host), m_work(new AssemblyWork(host.project, host.selection, host.viewport, this)),
      m_picks(new AssemblyPicks(host.project, *m_work, host.viewport, this)), m_keeping(new MateKeeping(host.project, *m_work, this)), m_mates(new MateMode(host, *m_work, this)),
      m_explode(new ExplodeMode(host, *m_work, this)),
      m_links(new LinkMode(host, *m_work, this)), m_gears(new GearMode(host, *m_work, this)), m_belts(new BeltMode(host, *m_work, this)),
      m_snap(new SnapMode(host, *m_work, this)), m_marks(new PlacementMarks(*m_work, host.viewport, this)), m_position(new PositionMode(host, *m_work, this)),
      m_checks(new LiftChecks(host.project, *m_work, host.library, this)), m_lifts(new LiftMode(host, *m_work, *m_checks, this)),
      m_motion(new MotionMode(host, *m_work, *m_keeping, this)),
      m_offers(new MateOffers(host, *m_work, *m_keeping, this)), m_makeItMove(new MakeItMove(host, *m_work, *m_mates, this)), m_bar(new AssemblyBar(*m_work)), m_tabs(&host.tree),
      m_tree(new AssemblyTree(*m_work)), m_properties(new AssemblyProperties(host.project, *m_work)),
      m_askFile([](QWidget &over, const QString &suggested) {
          return QFileDialog::getSaveFileName(&over, tr("Save the assembly"), suggested, tr("STEP files (*.step *.stp)"));
      }),
      m_saving(&AssemblyMode::makeStep, [](const Taken &) { return true; }, [this](const Taken &, const Made &made) { save(made); }) {
    setParent(&host.owner);
    new MateNotice(host, this);
    host.addBar(m_bar);
    host.tree.setTabVisible(host.tree.addTab(m_tree, tr("Assembly")), false);
    host.properties.insertWidget(host.properties.count() - 1, m_properties); // above the free space
    connect(&host.workspaces, &WorkspaceSwitch::shown, this, [this](WorkspaceSwitch::Workspace workspace) { show(workspace == WorkspaceSwitch::Assembly); });
    connect(m_bar, &AssemblyBar::exportWanted, this, &AssemblyMode::saveStep);
    connect(m_bar, &AssemblyBar::jointWanted, m_mates, &MateMode::openForChosen);
    connect(m_mates, &MateMode::openChanged, m_offers, &MateOffers::leave);
    connect(m_bar, &AssemblyBar::explodeWanted, m_explode, [this] { m_explode->isInUse() ? m_explode->close() : m_explode->open(); });
    connect(m_bar, &AssemblyBar::interferenceWanted, m_explode, &ExplodeMode::openCheck);
    connect(m_bar, &AssemblyBar::billWanted, this, &AssemblyMode::showBill);
    connect(m_bar, &AssemblyBar::linkWanted, m_links, &LinkMode::open);
    connect(m_bar, &AssemblyBar::motorWanted, m_links, [this] { m_links->drive(); });
    // One panel at a time.
    connect(m_mates, &MateMode::openChanged, m_links, [this] {
        if (m_mates->isInUse())
            closeOthers(m_mates);
    });
    connect(m_links, &LinkMode::openChanged, m_mates, [this] {
        if (m_links->isInUse()) {
            closeOthers(m_links);
            m_offers->leave();
        }
        showCovered();
    });
    connect(m_explode, &ExplodeMode::opening, m_mates, [this] {
        m_offers->leave();
        closeOthers(m_explode); // a motor that runs ends here, and its parts go back to where they stood
    });
    joinGears();
    joinBelts();
    joinPosition();
    auto *joints = new MateRows(host.project, *m_work, *m_checks);
    m_tree->addBelow(*joints);
    joinLifts(*joints);
    joinMotion();
    connect(joints, &MateRows::editWanted, m_mates, &MateMode::edit);
    connect(joints, &MateRows::linkWanted, m_links, &LinkMode::edit);
    connect(joints, &MateRows::driveWanted, m_links, &LinkMode::drive);
    if (auto *drawing = host.modes.find<InterfaceMode>()) {
        connect(joints, &MateRows::interfaceWanted, drawing, &InterfaceMode::open);
        connect(drawing, &InterfaceMode::refused, m_work, &AssemblyWork::said);
    }
    if (auto *placing = host.modes.find<LibraryPlacing>())
        placing->setDropped([this](const QJsonObject &part, const print_meshes::Placement &place, const QPointF &at) {
            m_explode->close();
            m_motion->close(); // the offered joints need the clicks
            if (!m_snap->drop(part, place, at))
                m_offers->drop(part, place, at);
        });
    connect(m_work, &AssemblyWork::said, this, [this](const QString &why) {
        m_said = why;
        announce();
    });
    connect(m_work, &AssemblyWork::listChanged, this, [this] { announce(); });
    connect(m_work, &AssemblyWork::choiceChanged, this, [this] {
        m_said.clear();
        m_saved.clear();
        announce();
    });
    auto *block = host.modes.find<StatusBlock>();
    block->add(*this, {.counts = [this] { return counts(); }});
    connect(m_work, &AssemblyWork::stateChanged, block, &StatusBlock::refresh);
    join(host.modes);
}

AssemblyMode::~AssemblyMode() = default;

/** The panel of a pair of gears, its tool in Model, and the motors for them. */
void AssemblyMode::joinGears() {
    connect(m_bar, &AssemblyBar::gearsWanted, m_gears, &GearMode::open);
    connect(m_gears, &GearMode::openChanged, m_mates, [this] {
        if (m_gears->isInUse()) {
            closeOthers(m_gears);
            m_offers->leave();
        }
        showCovered();
    });
    connect(m_gears, &GearMode::made, m_links, &LinkMode::edit); // where they can be turned and checked
    auto *motors = new GearDrive(m_host.project, *m_work, m_host.library, this);
    auto &box = m_links->panel().gears();
    box.setMotors(*motors);
    connect(&box, &GearLinkBox::changeWanted, m_gears, [this](const QString &link) { m_gears->edit(QString(link)); });
    connect(motors, &GearDrive::done, m_links, [this](const QString &why) {
        if (m_links->isInUse())
            m_links->panel().refuse(why);
    });
    m_tree->setMore([this, motors](QMenu &menu, const QString &path) {
        auto *position = menu.addAction(tr("Position…"), m_position, [this, path] {
            closeOthers(nullptr); // another panel would take the part for itself
            m_work->choose({path});
            m_position->open();
        });
        position->setObjectName(u"position-part"_s);
        position->setToolTip(tr("Places the part by rules, such as centred on another one"));
        if (const auto instance = AssemblyList::lastOf(path); m_lifts->isMechanism(instance)) {
            auto *lift = menu.addAction(tr("Lift mechanism…"), m_lifts, [this, instance] { m_lifts->open(instance); });
            lift->setObjectName(u"lift-check"_s);
            lift->setToolTip(tr("Compares the weight that it lifts with the range of its springs"));
        }
        motors->addTo(menu, path);
        if (!m_snap->isMotor(path))
            return;
        auto *beside = menu.addAction(tr("Set beside a rail end…"), m_snap, [this, path] { m_snap->pickRail(path); });
        beside->setObjectName(u"motor-beside-rail"_s);
        beside->setToolTip(tr("The next click picks the rail, near the end where the motor goes"));
    });
    auto &tools = m_host.tools;
    tools.worksAnywhere(u"gear_pair"_s);
    tools.build(u"gear_pair"_s, [this, &tools] {
        tools.endActive(); // the panel has its own OK and Cancel, and Select goes on
        m_host.workspaces.go(WorkspaceSwitch::Assembly);
        if (m_work->placeAll())
            m_gears->open();
    }, [] {}, this);
}

/** The panels of a belt drive and of a motor at the end of a rail. */
void AssemblyMode::joinBelts() {
    connect(m_bar, &AssemblyBar::beltWanted, m_belts, &BeltMode::open);
    for (auto *tool : std::initializer_list<AssemblyTool *>{m_belts, m_snap, m_position, m_lifts})
        connect(tool, &AssemblyTool::openChanged, m_mates, [this, tool] {
            if (tool->isInUse()) {
                closeOthers(tool);
                m_offers->leave();
            }
            showCovered();
        });
    connect(m_belts, &BeltMode::made, m_links, &LinkMode::edit); // where it can be driven
    connect(&m_links->panel(), &LinkPanel::beltWanted, m_belts, [this](const QString &link) { m_belts->edit(QString(link)); });
    connect(m_picks, &AssemblyPicks::letGo, m_snap, [this](const QString &path, const QPointF &at) { m_snap->offer(path, at); });
}

/** The panel that positions parts, and the marks of those that are not placed yet. */
void AssemblyMode::joinPosition() {
    connect(m_bar, &AssemblyBar::positionWanted, m_position, &PositionMode::open);
    connect(m_explode, &ExplodeMode::openChanged, m_marks, [this] { m_marks->setLeftOut(m_explode->isInUse() || m_motion->isInUse()); });
}

/** The panel of a lift mechanism, and what opens it. */
void AssemblyMode::joinLifts(const MateRows &joints) {
    connect(&joints, &MateRows::liftWanted, m_lifts, &LiftMode::open);
    connect(m_lifts, &LiftMode::wanted, this, [this](const QString &instance) {
        const bool isBusy = m_mates->isInUse() || m_links->isInUse() || m_gears->isInUse() || m_belts->isInUse() || m_snap->isInUse() || m_position->isInUse() ||
                            m_explode->isInUse() || m_motion->isInUse() || m_offers->wantsEscape();
        if (isOpen() && !isBusy) // the list of joints and the menu lead there otherwise
            m_lifts->open(instance);
    });
    connect(m_offers, &MateOffers::ended, m_lifts, &LiftMode::offer, Qt::QueuedConnection); // another panel may be opening
}

/** The panel that moves the joints and looks for collisions. */
void AssemblyMode::joinMotion() {
    connect(m_bar, &AssemblyBar::motionWanted, m_motion, [this] { m_motion->isInUse() ? m_motion->close() : m_motion->open(); });
    connect(m_motion, &MotionMode::openChanged, m_mates, [this] {
        if (m_motion->isInUse()) {
            closeOthers(m_motion);
            m_offers->leave();
        }
        showCovered();
        m_marks->setLeftOut(m_explode->isInUse() || m_motion->isInUse());
    });
    connect(m_motion, &MotionMode::jointWanted, m_mates, &MateMode::openForChosen);
}

/** One panel at a time. */
void AssemblyMode::closeOthers(const QObject *kept) {
    const auto close = [kept](auto *panel) {
        if (panel != kept)
            panel->close();
    };
    close(m_mates);
    close(m_links);
    close(m_gears);
    close(m_belts);
    close(m_snap);
    close(m_position);
    close(m_lifts);
    close(m_explode);
    close(m_motion);
    if (kept)
        m_host.openProperties(true); // one that had opened them has closed them again
}

void AssemblyMode::showCovered() {
    if (m_properties)
        m_properties->setCovered(m_links->isInUse() || m_gears->isInUse() || m_belts->isInUse() || m_snap->isInUse() || m_position->isInUse() || m_lifts->isInUse() || m_motion->isInUse());
}

void AssemblyMode::show(bool isShown) {
    if (isShown == m_work->isShown())
        return;
    m_said.clear();
    if (!isShown) {
        m_offers->leave();
        closeOthers(nullptr);
    }
    m_work->setShown(isShown);
    m_picks->setShown(isShown);
    if (m_tabs && m_tree) {
        const int tab = m_tabs->indexOf(m_tree);
        if (isShown)
            m_tabBefore = m_tabs->currentWidget();
        m_tabs->setTabVisible(tab, isShown);
        if (isShown)
            m_tabs->setCurrentWidget(m_tree);
        else if (m_tabBefore)
            m_tabs->setCurrentWidget(m_tabBefore);
    }
    if (m_properties)
        m_properties->refresh();
    m_host.modes.find<StatusBlock>()->refresh();
    announce();
}

bool AssemblyMode::place(const QJsonObject &libraryPart) {
    if (!m_work->insert({{u"library"_s, libraryPart}}))
        return false;
    m_lifts->offer(AssemblyList::lastOf(m_work->chosen().value(0)));
    return true;
}

BillDialog *AssemblyMode::showBill() {
    auto *bill = new BillDialog(m_host.project, m_host.settings, BillDialog::systemWork(), m_host.viewport.window());
    bill->setAttribute(Qt::WA_DeleteOnClose);
    bill->open();
    return bill;
}

void AssemblyMode::saveStep() {
    if (isSaving())
        return;
    QString why;
    const auto taken = m_host.project.takeExport(R"({"assembly":true,"quality":"fine"})", &why);
    m_said = taken ? QString() : why;
    m_saved.clear();
    if (taken)
        m_saving.start({.bodies = taken, .project = m_host.project.name()});
    announce();
}

/** On a thread of its own: the file as bytes, written into a folder that goes again. */
AssemblyMode::Made AssemblyMode::makeStep(const Taken &taken, const JobToken &token) {
    const auto report = makeExport(taken.bodies, token.flag());
    if (!report.made)
        return {.file = {}, .problem = report.problem};
    const QTemporaryDir folder;
    if (!folder.isValid())
        return {.file = {}, .problem = folder.errorString()};
    ExportOptions options;
    options.project = taken.project;
    options.format = u"ap242"_s;
    options.folder = folder.path();
    options.onePerBody = false;
    const auto end = writeExport(*report.made, options, [&token](std::size_t, double) { return token.isCancelled(); });
    if (end.files.isEmpty())
        return {.file = {}, .problem = end.problem};
    QFile file(QDir(folder.path()).filePath(end.files.first().name));
    if (!file.open(QIODevice::ReadOnly))
        return {.file = {}, .problem = file.errorString()};
    return {.file = file.readAll(), .problem = {}};
}

void AssemblyMode::save(const Made &made) {
    if (made.file.isEmpty()) {
        m_said = made.problem.isEmpty() ? tr("The file could not be made") : made.problem;
    } else {
        const auto saved = FileSaving::save(m_host.viewport, m_host.project, m_host.settings, m_askFile, tr("assembly"), [&] { return made.file; }, u"step"_s);
        m_said = saved.problem;
        if (!saved.path.isEmpty())
            m_saved = tr("Saved as %1").arg(QFileInfo(saved.path).fileName());
    }
    announce();
}

std::optional<ModeStatus> AssemblyMode::status() const {
    if (!isOpen())
        return {};
    if (isSaving())
        return ModeStatus{tr("Making the STEP file…"), {}};
    return m_saved.isEmpty() ? std::nullopt : std::optional(ModeStatus{m_saved, {}});
}

QList<StatusBlock::Count> AssemblyMode::counts() const {
    if (!isOpen())
        return {};
    QStringList names;
    for (const auto &path : m_work->simplified())
        if (const auto *one = m_work->list().instance(path))
            names << one->name;
    names.sort();
    const int simplified = int(names.size()), missing = int(m_work->missing().size());
    const auto which = simplified > NAMES ? tr("Simplified: %1 sub-assemblies").arg(simplified) : tr("Simplified: %1").arg(names.join(u", "_s));
    const auto without = missing == 1 ? tr("1 part without a source") : tr("%1 parts without a source").arg(missing);
    const auto &placements = m_work->placements();
    const auto placed = tr("%1 placed", "how many parts stand where they belong").arg(placements.placed);
    const auto partly = tr("%1 partly placed", "how many parts can still go in some directions").arg(placements.partly);
    const auto free = tr("%1 free", "how many parts nothing positions").arg(placements.free);
    return {{.count = placements.placed, .text = placed, .spoken = placed},
            {.count = placements.partly, .text = partly, .spoken = partly},
            {.count = placements.free, .text = free, .spoken = free},
            {.count = simplified, .text = which, .spoken = which},
            {.count = missing, .text = tr("%1 missing").arg(missing), .spoken = without}};
}

std::optional<QString> AssemblyMode::hint() const {
    if (!isOpen())
        return {};
    if (!m_said.isEmpty())
        return m_said;
    if (m_work->list().instances.isEmpty())
        return tr("Nothing is placed yet · Choose Insert to place a part, or insert one from the library");
    if (!m_work->chosen().isEmpty())
        return m_work->choseGroup() ? tr("Drag it to move it, or use the arrow keys · Double-click opens it in place")
                                    : tr("Drag to move, or use the arrow keys, with Shift for larger steps · New sub-assembly puts the chosen parts together");
    if (const auto *open = m_work->list().instance(m_work->open()))
        return tr("%1 is open: what you choose and insert belongs to it · Esc closes it").arg(open->name);
    return tr("Click a part to choose it, with Shift for more · Double-click a sub-assembly to open it");
}

std::optional<QString> AssemblyMode::name() const {
    if (!isOpen())
        return {};
    const auto &chosen = m_work->chosen();
    if (chosen.size() > 1)
        return tr("%1 placed parts").arg(chosen.size());
    const auto *one = m_work->list().instance(chosen.isEmpty() ? m_work->open() : chosen.first());
    return one ? one->name : tr("Assembly");
}

std::optional<QString> AssemblyMode::properties() const {
    if (!isOpen())
        return {};
    if (m_work->chosen().size() == 1)
        return QString();
    return m_work->chosen().isEmpty() ? tr("Choose a placed part to see where it stands.") : tr("They move together. Choose one of them to change its position.");
}

QWidget *AssemblyMode::bar() const { return m_bar; }
bool AssemblyMode::isOpen() const { return m_work->isShown(); }
bool AssemblyMode::wantsEscape() const { return isOpen() && (!m_work->chosen().isEmpty() || !m_work->open().isEmpty()); }

void AssemblyMode::escape() {
    if (m_picks->cancel())
        return;
    if (!m_work->chosen().isEmpty())
        m_work->choose({});
    else
        m_work->closeGroup();
}

QList<SearchEntry> AssemblyMode::searchEntries() const { return m_bar ? m_bar->searchEntries(isOpen()) : QList<SearchEntry>(); }
bool AssemblyMode::useEntry(const QString &entry) { return m_bar && m_bar->use(entry); }
