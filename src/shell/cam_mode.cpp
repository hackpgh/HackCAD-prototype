#include "cam_mode.h"

#include "bit_words.h"
#include "bit_library.h"
#include "blank_layer.h"
#include "board_source.h"
#include "board_work.h"
#include "cam_bar.h"
#include "cam_paths.h"
#include "cut_panel.h"
#include "cut_shape.h"
#include "job_overview.h"
#include "job_panel.h"
#include "library_rail.h"
#include "machine_desk.h"
#include "post_desk.h"
#include "project.h"
#include "read_soon.h"
#include "region_pick.h"
#include "screen_part.h"
#include "selection.h"
#include "setup_panel.h"
#include "setup_tree.h"
#include "setup_work.h"
#include "simulation_bar.h"
#include "simulation_desk.h"
#include "simulation_panel.h"
#include "sketch_command.h"
#include "stock_facts.h"
#include "stock_library.h"
#include "tool_library_dialog.h"
#include "tool_register.h"
#include "toolpath_layer.h"
#include "workholding_field.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QSet>

#include <algorithm>
#include <functional>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int SOON = 60; ///< In ms.

/** Whether a blank can be a piece of it. */
bool isFlat(const StockFacts &stock) { return QStringList{u"board"_s, u"sheet"_s, u"rough"_s, u"bar"_s, u"plate"_s}.contains(stock.form); }

} // namespace

CamMode::CamMode(const ModeHost &host)
    : m_host(host), m_bar(new CamBar), m_overview(new JobOverview), m_panel(new JobPanel(host.project)), m_cut(new CutPanel(host.project)),
      m_setups(new SetupWork(host, this)), m_boards(new BoardWork(host, this)), m_layer(new BlankLayer(host.viewport, host.workspaces, this)), m_lines(new ToolpathLayer(host.viewport, host.workspaces, this)), m_paths(new CamPaths(host.project, this)),
      m_machines(new MachineLibrary(host.settings, this)),
      m_bits(new BitLibrary(host.settings, this)), m_desk(new SimulationDesk(m_host, [this] { return machineList(); }, this)),
      m_post(new PostDesk(m_host, [this] { return machineList(); }, m_desk->run(), this)),
      m_machineDesk(new MachineDesk(m_host, *m_machines, [this] { return m_post->folder(); }, this)),
      m_reader(host.project, u"jobs"_s, [this](const QJsonObject &answer) { take(answer); }),
      m_planner(host.project, u"job_plan"_s, [this](const QJsonObject &plan) {
          if (!m_isSettingUp)
              return;
          m_plan = plan;
          m_panel->showPlan(plan);
          showBlank();
      }),
      m_chooser(host.project, u"bit_choice"_s, [this](const QJsonObject &choice) {
          if (m_isCutting)
              m_cut->showChoice(choice);
      }) {
    setParent(&host.owner);
    m_bar->hide();
    host.addBar(m_bar);
    nameScreenPart(*m_panel, "DLG-CAM-01"_L1, tr("Job setup"));
    nameScreenPart(*m_cut, "SCR-CAM-02"_L1, tr("Cut"));
    m_overview->setObjectName(u"camOverview"_s);
    for (QWidget *widget : {static_cast<QWidget *>(m_overview.data()), static_cast<QWidget *>(m_panel.data()), static_cast<QWidget *>(m_cut.data())}) {
        widget->hide();
        host.properties.insertWidget(host.properties.count() - 1, widget, widget == m_overview ? 0 : 1); // above the free space; the forms are long
    }
    m_soon.setSingleShot(true);
    m_soon.setInterval(SOON);
    connect(&m_soon, &QTimer::timeout, this, [this] {
        read();
        ask();
    });

    // The tool is not kept, as the parts stay to be looked at and picked while the panel is open.
    host.tools.worksAnywhere(u"job_setup"_s); // it goes to CAM itself
    host.tools.build(u"job_setup"_s, [this, &tools = host.tools] {
        tools.endActive();
        m_host.workspaces.go(WorkspaceSwitch::Cam);
        open(m_jobs.isEmpty());
    }, [] {}, this);
    connect(m_bar, &CamBar::jobWanted, this, [this] { open(m_jobs.isEmpty()); });
    connect(m_bar, &CamBar::setupWanted, this, [this] { openSetup({}); });
    connect(m_bar, &CamBar::sheetWanted, this, [this] {
        if (const auto *shown = job())
            m_post->showSheet(*shown);
    });
    connect(m_bar, &CamBar::postWanted, this, &CamMode::post);
    connect(m_desk, &SimulationDesk::postWanted, this, &CamMode::post);
    connect(m_post, &PostDesk::fixWanted, this, &CamMode::fix);
    connect(m_post, &PostDesk::changed, this, &CamMode::read);
    connect(m_panel, &JobPanel::machineSetupWanted, m_machineDesk, &MachineDesk::open);
    connect(m_machineDesk, &MachineDesk::kept, this, [this](const QString &machine) {
        if (m_isSettingUp)
            m_panel->useMachine(machine);
    });
    connect(m_setups, &SetupWork::wanted, this, &CamMode::acceptSetup);
    connect(m_setups, &SetupWork::cancelled, this, &CamMode::close);
    connect(m_bar, &CamBar::boardWanted, this, &CamMode::importBoard);
    connect(m_bar, &CamBar::reliefWanted, this, [this] {
        m_host.showModel();
        m_host.tools.start(u"carved_relief"_s);
    });
    connect(m_boards, &BoardWork::wanted, this, &CamMode::acceptBoard);
    connect(m_boards, &BoardWork::cancelled, this, &CamMode::close);
    connect(m_boards, &BoardWork::libraryWanted, this, [this] { openLibrary([](ToolLibraryDialog &) {}); });
    connect(m_setups, &SetupWork::said, this, [this](const QString &words) {
        m_refused = words;
        announce();
    });

    connect(m_overview, &JobOverview::setupWanted, this, [this] { open(m_jobs.isEmpty()); });
    connect(m_overview, &JobOverview::newWanted, this, [this] { open(true); });
    connect(m_overview, &JobOverview::deleteWanted, this, [this] { run(u"delete_job"_s, {{u"job"_s, m_job}}); });
    connect(m_bar, &CamBar::cutWanted, this, &CamMode::planCut);
    connect(m_bar, &CamBar::simulateWanted, this, &CamMode::simulate);
    connect(m_desk, &SimulationDesk::closeWanted, this, &CamMode::close);
    connect(m_desk, &SimulationDesk::changed, this, [this] {
        showChosen();
        announce();
        read(); // the core says whether the simulation is of the job as it is
    });
    connect(m_overview, &JobOverview::simulateWanted, this, &CamMode::simulate);
    connect(m_overview, &JobOverview::cutWanted, this, [this] { planCut(u"pocket"_s); });
    connect(m_overview, &JobOverview::modelWanted, this, [this] { run(u"add_model_operations"_s, {{u"setup"_s, m_overview->setups().setup()}}); });
    connect(m_overview, &JobOverview::renumberWanted, this, &CamMode::renumber);
    connect(m_overview, &JobOverview::jobChosen, this, [this](const QString &job) {
        m_job = job;
        readPaths();
        show();
    });
    auto &setups = m_overview->setups();
    connect(&setups, &SetupTree::setupChosen, this, &CamMode::showChosen);
    connect(m_desk, &SimulationDesk::operationWanted, &setups, &SetupTree::choose);
    connect(&setups, &SetupTree::openWanted, this, &CamMode::openCut);
    connect(&setups, &SetupTree::moveWanted, this, [this](const QString &operation, int to) { run(u"move_operation"_s, {{u"operation"_s, operation}, {u"to"_s, to}}); });
    connect(&setups, &SetupTree::onWanted, this, [this](const QString &operation, bool on) { run(u"change_operation"_s, {{u"operation"_s, operation}, {u"on"_s, on}}); });
    connect(&setups, &SetupTree::deleteOperationWanted, this, [this](const QString &operation) { run(u"delete_operation"_s, {{u"operation"_s, operation}}); });
    connect(&setups, &SetupTree::changeSetupWanted, this, &CamMode::openSetup);
    connect(&setups, &SetupTree::exportWanted, this, [this](const QString &setup, const QString &format) {
        const auto *shown = job();
        if (const auto *side = shown ? setupOf(*shown, setup) : nullptr)
            m_setups->exportSide(*shown, *side, format);
    });
    connect(&setups, &SetupTree::deleteSetupWanted, this, [this](const QString &setup) { run(u"delete_setup"_s, {{u"setup"_s, setup}}); });

    connect(m_panel, &JobPanel::edited, this, &CamMode::ask);
    connect(m_panel, &JobPanel::accepted, this, &CamMode::accept);
    connect(m_panel, &JobPanel::cancelled, this, &CamMode::close);
    connect(m_panel, &JobPanel::pickingChanged, this, &CamMode::setClick);
    connect(&m_panel->holding(), &WorkholdingField::pickingChanged, this, [this] {
        setClick();
        takeJawFace(); // one may be selected already
    });
    connect(m_cut, &CutPanel::edited, this, &CamMode::ask);
    connect(m_cut, &CutPanel::accepted, this, &CamMode::acceptCut);
    connect(m_cut, &CutPanel::cancelled, this, &CamMode::close);
    connect(m_cut, &CutPanel::otherBitWanted, this, [this] { openLibrary([](ToolLibraryDialog &) {}); });
    connect(m_cut, &CutPanel::newBitWanted, this, [this](const QJsonObject &bit) { openLibrary([&bit](ToolLibraryDialog &library) { library.addBit(bit); }); });
    connect(&m_cut->shape(), &CutShape::selectionWanted, this, [this] {
        if (const auto geometry = selected(); !geometry.isEmpty()) {
            m_cut->shape().setGeometry(geometry);
            ask();
            announce();
        }
    });
    connect(m_paths, &CamPaths::changed, this, [this] { m_lines->setPaths(m_paths->paths()); });
    connect(m_paths, &CamPaths::changed, this, &CamMode::show, Qt::QueuedConnection); // a row of the list may have made the change
    // Also while another tab is shown: no path is there that was worked out before a change (R-CAM-012 C7).
    connect(&host.project, &Project::changed, m_paths, &CamPaths::outdate);
    connect(&host.project, &Project::bodiesChanged, m_paths, &CamPaths::outdate);
    connect(m_bits, &BitLibrary::read, this, &CamMode::ask);
    connect(m_layer, &BlankLayer::zeroWanted, this, &CamMode::setZero);
    connect(m_machines, &MachineLibrary::changed, this, [this] {
        m_panel->setMachines(m_machines->machines());
        showMachine();
        m_paths->outdate();
        m_post->check();
        m_soon.start();
    });
    connect(&host.library.stocks(), &StockLibrary::read, this, &CamMode::offerStocks);
    connect(&host.workspaces, &WorkspaceSwitch::shown, this, [this] {
        read();
        show();
    });
    connect(&host.selection, &Selection::changed, this, [this] {
        takeJawFace();
        announce();
    });
    readSoonAfterChanges(host.project, *this, m_soon);
    host.onNarrowChanged([this] { m_isRailOpened = isPanelOpen() && m_host.openProperties(true); });
    m_panel->setMachines(m_machines->machines());
    join(host.modes);
}

CamMode::~CamMode() {
    delete m_bar.data(); // the window may be deleting them already
    delete m_overview.data();
    delete m_panel.data();
    delete m_cut.data();
    delete m_setups; // with its panel
    delete m_boards;
}

bool CamMode::isShown() const { return !m_host.project.isClosed() && m_host.workspaces.workspace() == WorkspaceSwitch::Cam; }

bool CamMode::isReading() const { return m_soon.isActive() || m_reader.isRunning() || m_planner.isRunning() || m_chooser.isRunning() || m_setups->isReading() || m_boards->isReading() || m_paths->isRunning() || m_post->isRunning() || m_machineDesk->isRunning() || (m_isCutting && m_bits->isReading()); }

JobPanel &CamMode::panel() const { return *m_panel; }

CutPanel &CamMode::cut() const { return *m_cut; }

JobOverview &CamMode::overview() const { return *m_overview; }

QWidget *CamMode::bar() const { return m_bar; }

bool CamMode::wantsEscape() const { return isShown() && isPanelOpen(); }

bool CamMode::isPanelOpen() const { return m_isSettingUp || m_isCutting || m_isSimulating || m_setups->isOpen() || m_boards->isOpen(); }

bool CamMode::isPlaying() const { return m_isSimulating && m_desk->canPlay(); }

const CamJob *CamMode::jobNamed(const QString &id) const {
    const auto found = std::ranges::find(m_jobs, id, &CamJob::id);
    return found == m_jobs.end() ? nullptr : &*found;
}

// trace: R-ELEC-016.C4
void CamMode::openJob(const QString &job) {
    m_host.workspaces.go(WorkspaceSwitch::Cam);
    m_wanted = job;
    read();
}

const CamJob *CamMode::job() const {
    const auto found = std::ranges::find(m_jobs, m_job, &CamJob::id);
    return found == m_jobs.end() ? nullptr : &*found;
}

void CamMode::projectStarted() {
    m_paths->outdate();
    m_jobs.clear();
    m_job.clear();
    m_post->projectStarted();
    m_desk->clear();
    close();
    show();
}

void CamMode::workspaceLeft() {
    m_reader.cancel();
    m_paths->outdate();
    m_soon.stop();
    m_wanted.reset();
    close();
}

/** Whether the shapes of the model are not those of its steps: a rebuild runs or is to come, and the project says when it is done. */
// trace: R-HIST-016.C3
bool CamMode::isRebuilding() const { return m_host.project.rebuild().isRunning || m_host.project.rebuildWaits(); }

QJsonArray CamMode::machineList() const {
    QJsonArray machines;
    for (const auto &machine : m_machines->machines())
        machines.append(machine.read);
    return machines;
}

void CamMode::read() {
    if (!isShown() || isRebuilding())
        return;
    m_reader.read({{u"machines"_s, machineList()}, {u"posted"_s, m_post->posted()}, {u"simulated"_s, m_post->simulated()}});
}

void CamMode::readPaths() {
    if (isShown() && !isRebuilding())
        m_paths->read(m_job, machineList());
}

void CamMode::ask() {
    if (isRebuilding())
        return; // m_soon asks again
    if (isShown() && m_isSettingUp)
        m_planner.read(m_panel->question());
    if (isShown()) {
        m_setups->ask();
        m_boards->ask(m_bits->bits());
    }
    if (isShown() && m_isCutting) {
        auto question = m_cut->question();
        question.insert(u"bits"_s, m_bits->bits());
        m_chooser.read(question);
    }
}

void CamMode::take(const QJsonObject &answer) {
    if (!answer.contains("jobs"_L1))
        return;
    m_jobs.clear();
    for (const auto &one : answer["jobs"_L1].toArray())
        m_jobs << CamJob::from(one.toObject());
    if (m_jobs.isEmpty())
        m_job.clear();
    else if (std::exchange(m_isNew, false) || !job()) {
        m_job = m_jobs.last().id;
        if (m_boards->takeNew()) // its narrow gaps are the first thing to know
            openCut(BoardWork::firstIsolation(*job()));
    }
    if (const auto *wanted = !m_wanted || m_jobs.isEmpty() ? nullptr : m_wanted->isEmpty() ? &m_jobs.last() : jobNamed(*m_wanted)) {
        m_wanted.reset();
        m_job = wanted->id;
        openCut(BoardWork::firstIsolation(*wanted));
    }
    if (m_library)
        m_library->showTools(job() ? job()->tools : QList<CamTool>(), job() ? job()->gap : QString());
    if (m_isCutting && (!job() || (!m_cut->operation().isEmpty() && !operationOf(*job(), m_cut->operation())))) {
        close(); // it was undone, or deleted with its setup
        readPaths();
        return;
    }
    if (!m_boards->canStay(job()))
        close();
    if (m_setups->isOpen() && (!job() || job()->id != m_setups->panel().job() || (!m_setups->panel().setup().isEmpty() && !setupOf(*job(), m_setups->panel().setup()))))
        close();
    readPaths();
    show();
}

void CamMode::show() {
    if (!m_bar || !m_overview || !m_panel)
        return;
    const bool isOn = isShown();
    if (const auto shown = std::ranges::find(m_jobs, m_job, &CamJob::id); shown != m_jobs.end()) {
        m_paths->putInto(*shown);
        if (m_isCutting)
            m_cut->shape().showPath(operationOf(*shown, m_cut->operation()));
        m_boards->showJob(*shown);
    }
    m_bar->showJob(job() != nullptr);
    m_overview->showJobs(m_jobs, m_job);
    m_overview->setVisible(isOn && !isPanelOpen());
    m_setups->show(isOn);
    m_boards->show(isOn);
    m_cut->setVisible(isOn && m_isCutting);
    m_panel->setVisible(isOn && m_isSettingUp);
    m_desk->show(job(), isOn && m_isSimulating);
    m_overview->showSimulationOld(m_desk->isOutOfDate());
    showChosen();
    announce();
}

/** The blank as the chosen setup has it, and the paths of its operations. */
void CamMode::showChosen() {
    showBlank();
    QSet<QString> operations;
    if (const auto *shown = job(); shown && !m_isSettingUp && !m_setups->isOpen() && !isPlaying())
        for (const auto &setup : shown->setups)
            if (setup.id == m_overview->setups().setup())
                for (const auto &operation : setup.operations)
                    operations << operation.id;
    m_lines->show(operations, m_isCutting ? m_cut->operation() : m_boards->isOpen() ? m_boards->operation() : m_overview->setups().operation());
}

/** The blank of the job that is being set up, else that of the job as the chosen setup has it. */
void CamMode::showBlank() {
    if (m_isSettingUp) {
        m_layer->showBlank(BlankPlace::from(m_plan["box"_L1].toObject(), m_plan["frame"_L1].toObject()), m_plan["fit"_L1].toString() == "large"_L1,
                           m_plan["size"_L1].toString());
        m_layer->showHolds(SimulatedBox::listFrom(m_plan["grip"_L1]["holds"_L1]));
        return;
    }
    const auto *shown = job();
    if (!shown || shown->setups.isEmpty() || m_setups->isOpen() || isPlaying()) { // the turn and the simulation draw the blank themselves
        m_layer->showBlank({});
        m_layer->showHolds({});
        return;
    }
    const auto chosen = std::ranges::find(shown->setups, m_overview->setups().setup(), &CamSetup::id);
    const auto &setup = chosen == shown->setups.end() ? shown->setups.first() : *chosen;
    m_layer->showBlank(setup.place, shown->isTooLarge, shown->size);
    m_layer->showHolds(setup.grip ? setup.grip->holds : QList<SimulatedBox>());
}

/** Those of the project first, then the library, each metal in its alloys. */
void CamMode::offerStocks() {
    if (!m_isSettingUp)
        return;
    QList<BlankStock> stocks;
    QSet<QString> known;
    for (const auto &stock : readStocks(m_host.project).all)
        if (isFlat(stock) && !known.contains(stock.id)) {
            stocks << BlankStock{.id = stock.id, .name = stock.name, .stock = stock.stock};
            known << stock.id;
        }
    const auto add = [&](const LibraryStock &stock, const QString &id, const QString &name) {
        if (!known.contains(id))
            stocks << BlankStock{.id = id, .name = name, .stock = stock.wanted(id)};
        known << id;
    };
    for (const auto &stock : m_host.library.stocks().stocks()) {
        if (!isFlat(stock))
            continue;
        if (stock.alloys.isEmpty())
            add(stock, stock.id, stock.name);
        for (const auto &alloy : stock.alloys)
            add(stock, alloy.id, alloy.name);
    }
    m_panel->setStocks(stocks);
}

void CamMode::open(bool isNew) {
    if (!isShown())
        return;
    close(); // a cut
    m_plan = {};
    m_isSettingUp = true;
    m_machines->readAgain();
    offerStocks();
    m_panel->setMachines(m_machines->machines());
    if (const auto *shown = isNew ? nullptr : job())
        m_panel->edit(*shown, m_overview->setups().setup());
    else
        m_panel->begin(m_jobs.isEmpty() ? m_host.project.name() : QString(), // a further job would have the same name
                       m_host.selection.items().empty() ? QString() : QString::fromStdString(m_host.selection.items().front().body));
    m_layer->setClick(BlankLayer::Click::Corners);
    m_isRailOpened = m_host.openProperties(true) || m_isRailOpened;
    show();
    ask();
}

void CamMode::close() {
    m_refused.clear();
    if (!isPanelOpen())
        return;
    m_isCutting = m_isSettingUp = m_isSimulating = false;
    m_setups->close();
    m_boards->close();
    if (m_library)
        m_library->reject();
    m_planner.cancel();
    m_chooser.cancel();
    m_plan = {};
    m_layer->setClick(BlankLayer::Click::Nothing);
    if (std::exchange(m_isRailOpened, false))
        m_host.openProperties(false);
    show();
}

void CamMode::accept() {
    const bool isNew = m_panel->job().isEmpty();
    if (!isNew && !m_panel->isDifferent()) {
        close();
        return;
    }
    auto args = m_panel->arguments();
    if (isNew)
        args.insert(u"fromModel"_s, true); // the cuts that its shapes ask for (R-CAM-009 C1)
    if (!run(isNew ? u"add_job"_s : u"change_job"_s, args)) {
        m_panel->refuse(m_refused);
        return;
    }
    m_isNew = isNew;
    close();
}

/** What the next click in the view means while a job is set up: a point for the zero, a face for the jaws, or a corner for the zero. */
void CamMode::setClick() {
    if (m_isSettingUp)
        m_layer->setClick(m_panel->isPicking() ? BlankLayer::Click::AnyPoint : m_panel->holding().isPicking() ? BlankLayer::Click::Nothing : BlankLayer::Click::Corners);
    announce();
}

// trace: R-CAM-022.C1, R-CAM-022.C2
/** Takes the face that is selected as the one in the jaws, when the panel asks for it. */
void CamMode::takeJawFace() {
    auto &holding = m_panel->holding();
    if (!m_isSettingUp || !holding.isPicking() || m_host.selection.items().empty())
        return;
    const auto &item = m_host.selection.items().back();
    if (item.kind != render::Kind::face)
        return holding.refuse(tr("Click a face: an edge or a whole part cannot sit in the jaws."));
    if (QString::fromStdString(item.body) != m_panel->heldBody())
        return holding.refuse(tr("Click a face of the blank: the jaws hold it as it was cast or sawn, and not another part."));
    QString why;
    const auto named = nameOfFace(m_host.project, item, &why);
    if (!named["face"_L1].isObject())
        return holding.refuse(why.isEmpty() ? tr("This face has no name that a job can keep. Click another one.") : why);
    holding.setFace(named["face"_L1].toObject());
}

/** What is selected in the view, as an operation takes it; empty when it cannot, and the panel says why. */
QJsonArray CamMode::selected() {
    QString why;
    const auto geometry = geometryOf(m_host.project, m_host.selection.items(), job() ? job()->body : QString(), m_cut->type(), why);
    if (geometry.isEmpty())
        m_cut->shape().refuse(why);
    return geometry;
}

/** Opens the panel for a new operation in the chosen setup, for what is selected. */
void CamMode::planCut(const QString &type) {
    if (!isShown() || !job())
        return;
    close();
    m_cut->begin(*job(), m_overview->setups().setup(), type, {});
    if (!m_host.selection.items().empty())
        if (const auto geometry = selected(); !geometry.isEmpty())
            m_cut->shape().setGeometry(geometry);
    openPanel();
}

/** Opens the panel for an operation that is there. */
void CamMode::openCut(const QString &operation) {
    if (!isShown() || !job() || !operationOf(*job(), operation))
        return;
    close(); // this shows the jobs again, so what pointed into them before is gone
    const auto *shown = job();
    const auto *known = operationOf(*shown, operation);
    if (BoardWork::isFor(*known)) {
        const auto *machine = m_machines->find(shown->machine);
        m_boards->open(shown->id, operation, machine ? machine->read : QJsonObject());
        return openPanel(false);
    }
    m_cut->edit(*shown, *known);
    openPanel();
}

/** Opens the panel for a setup that is there, or for another one when `setup` is empty. */
// trace: DLG-CAM-02.I1
void CamMode::openSetup(const QString &setup) {
    if (!isShown() || !job() || (!setup.isEmpty() && !setupOf(*job(), setup)))
        return;
    close(); // this shows the jobs again, so what pointed into them before is gone
    const auto *shown = job();
    const auto *known = setupOf(*shown, setup);
    const auto *machine = m_machines->find(shown->machine);
    m_setups->open(*shown, known, machine ? machine->read : QJsonObject());
    m_isRailOpened = m_host.openProperties(true) || m_isRailOpened;
    show();
    ask();
}

// trace: SCR-CAM-05.I1, DLG-CAM-07.I1
void CamMode::importBoard() {
    if (!isShown())
        return;
    close();
    m_boards->openImport(m_machines->machines(), job() ? job()->machine : QString());
    openPanel(false);
}

void CamMode::acceptBoard(const QString &command, const QJsonObject &args) {
    if (!run(command, args))
        return m_boards->refuse(m_refused);
    if (!m_boards->finish())
        return;
    m_isNew = true;
    close();
}

void CamMode::acceptSetup(const QString &command, const QJsonObject &args) {
    if (run(command, args))
        close();
    else
        m_setups->panel().refuse(m_refused);
}

void CamMode::openPanel(bool isCut) {
    m_isCutting = isCut;
    showMachine();
    m_machines->readAgain();
    m_bits->readAgain(); // it asks again when they are there
    m_isRailOpened = m_host.openProperties(true) || m_isRailOpened;
    show();
    ask();
}

/** The operation and the material of the job are one step of undo. */
void CamMode::acceptCut() {
    const auto material = m_cut->material();
    const auto group = newId();
    const bool isNew = m_cut->operation().isEmpty();
    if (m_cut->isCutDifferent() && !run(isNew ? u"add_operation"_s : u"change_operation"_s, m_cut->arguments(), group)) {
        m_cut->refuse(m_refused);
        return;
    }
    if (material && !run(u"change_job"_s, {{u"job"_s, m_job}, {u"material"_s, *material}}, group)) {
        m_cut->refuse(m_refused);
        return;
    }
    close();
}

void CamMode::openLibrary(const std::function<void(ToolLibraryDialog &)> &start) {
    delete m_library.data();
    m_library = new ToolLibraryDialog(*m_bits, m_cut->window());
    m_library->setAttribute(Qt::WA_DeleteOnClose);
    m_library->offerUse();
    if (const auto *shown = job())
        m_library->showTools(shown->tools, shown->gap);
    connect(m_library, &ToolLibraryDialog::used, this, [this](const QJsonObject &bit) {
        if (m_boards->isOpen())
            m_boards->setBit(bit);
        else
            m_cut->setBit(bit);
    });
    connect(m_library, &ToolLibraryDialog::renumberWanted, this, &CamMode::renumber);
    start(*m_library);
    m_library->open();
}

// trace: SCR-CAM-03.I1
void CamMode::simulate() {
    if (!isShown() || !job())
        return;
    if (!m_isSimulating) {
        close();
        m_isSimulating = true;
        m_isRailOpened = m_host.openProperties(true) || m_isRailOpened;
    }
    show();
    m_desk->simulate();
}

// trace: DLG-CAM-03.I1
void CamMode::post() {
    const auto *shown = job();
    if (!isShown() || !shown)
        return;
    const auto *machine = m_machines->find(shown->machine);
    m_post->open(*shown, machine ? machine->read : QJsonObject());
    m_machines->readAgain(); // a profile may have changed; the dialog checks again then
}

/** Opens the place where this is put right. */
// trace: R-CAM-023.C12, DLG-CAM-03.E5
void CamMode::fix(const PostReason &reason) {
    const auto *shown = job();
    if (!isShown() || !shown)
        return;
    switch (fixOf(reason)) {
    case PostFix::Simulate:
        return simulate();
    case PostFix::Finding: {
        simulate();
        const auto &findings = m_desk->run().result().findings;
        const auto found = std::ranges::find_if(findings, [&](const SimulatedFinding &one) { return one.operation == reason.operation && one.moment == reason.moment; });
        if (found != findings.end())
            m_desk->goTo(int(found - findings.begin()));
        return;
    }
    case PostFix::Operation:
        return openCut(reason.operation);
    case PostFix::Setup: {
        const auto turned = std::ranges::find(shown->setups, true, &CamSetup::isBottom); // which has the pins
        return openSetup(!reason.setup.isEmpty() ? reason.setup : turned != shown->setups.end() ? turned->id : shown->setups.first().id);
    }
    case PostFix::Job:
    case PostFix::Machine:
        close();
        if (!reason.setup.isEmpty())
            m_overview->setups().choose(reason.setup);
        return open(false);
    case PostFix::UpdateBoard:
        return m_overview->source().bringUp();
    case PostFix::OtherBoard:
        close();
        return m_overview->source().chooseOther();
    }
}

void CamMode::showMachine() {
    const auto *shown = job();
    const auto *machine = shown ? m_machines->find(shown->machine) : nullptr;
    m_cut->setMachine(machine ? machine->read : QJsonObject());
}

// trace: R-CAM-008.C7
void CamMode::renumber() { run(u"renumber_tools"_s, {{u"job"_s, m_job}}); }

bool CamMode::run(const QString &type, const QJsonObject &args, const QString &group) {
    const bool isDone = m_host.project.execute(commandText(type, args, group.isEmpty() ? newId() : group));
    m_refused = isDone ? QString() : m_host.project.problem();
    read();
    announce();
    return isDone;
}

// trace: R-CAM-003.C1, DLG-CAM-01.I2, SCR-CAM-01.E5
void CamMode::setZero(const QJsonObject &zero) {
    if (m_isSettingUp)
        m_panel->setZero(zero);
    else if (job())
        run(u"change_job"_s, {{u"job"_s, m_job}, {u"zero"_s, zero}});
}

std::optional<QString> CamMode::hint() const {
    if (!isShown())
        return {};
    if (!m_refused.isEmpty() && !isPanelOpen())
        return m_refused;
    if (m_isSettingUp)
        return m_panel->isPicking()              ? tr("Click the point on the blank where you touch off the bit")
               : m_panel->holding().isPicking() ? tr("Click the face that sits in the jaws")
                                                : tr("Click a corner of the blank to put the zero there, or drag the zero");
    if (m_setups->isOpen())
        return tr("The pins stand beside the part, on the line around which the blank is turned");
    if (m_boards->isOpen())
        return m_boards->hint();
    if (m_isCutting)
        return m_cut->shape().isShapeMissing()
                   ? tr("Click %1 in the view, then Use selection").arg(cutKind(m_cut->type())->pick)
                   : tr("Choose the bit and how fast it cuts");
    if (m_isSimulating)
        return m_desk->canPlay() ? tr("Drag the scrubber to any move · Space plays and pauses") : tr("The simulation cuts the blank on the screen, before a real bit does");
    return job() ? tr("Drag the zero to another corner of the blank, or change the job with Job setup") : tr("Click Job setup to choose the machine and the blank");
}

std::optional<QString> CamMode::name() const {
    if (!isShown() || (!isPanelOpen() && !m_host.selection.items().empty()))
        return {};
    return isPanelOpen() ? QString() : job() ? job()->name : tr("Machining");
}

std::optional<QString> CamMode::properties() const { return name() ? std::optional(QString()) : std::nullopt; }
