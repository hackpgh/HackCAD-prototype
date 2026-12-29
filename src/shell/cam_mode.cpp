#include "cam_mode.h"

#include "blank_layer.h"
#include "cam_bar.h"
#include "job_overview.h"
#include "job_panel.h"
#include "library_rail.h"
#include "project.h"
#include "screen_part.h"
#include "selection.h"
#include "setup_tree.h"
#include "sketch_command.h"
#include "stock_facts.h"
#include "stock_library.h"
#include "tool_register.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QSet>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int SOON = 60; ///< In ms.

/** Whether a blank can be a piece of it. */
bool isFlat(const StockFacts &stock) { return QStringList{u"board"_s, u"sheet"_s, u"rough"_s, u"bar"_s, u"plate"_s}.contains(stock.form); }

} // namespace

CamMode::CamMode(const ModeHost &host)
    : m_host(host), m_bar(new CamBar), m_overview(new JobOverview), m_panel(new JobPanel(host.project)),
      m_layer(new BlankLayer(host.viewport, host.workspaces, this)), m_machines(new MachineLibrary(host.settings, this)),
      m_reader(host.project, u"jobs"_s, [this](const QJsonObject &answer) { take(answer); }),
      m_planner(host.project, u"job_plan"_s, [this](const QJsonObject &plan) {
          if (!m_isSettingUp)
              return;
          m_plan = plan;
          m_panel->showPlan(plan);
          showBlank();
      }) {
    setParent(&host.owner);
    m_bar->hide();
    host.addBar(m_bar);
    nameScreenPart(*m_panel, "DLG-CAM-01"_L1, tr("Job setup"));
    m_overview->setObjectName(u"camOverview"_s);
    for (QWidget *widget : {static_cast<QWidget *>(m_overview.data()), static_cast<QWidget *>(m_panel.data())}) {
        widget->hide();
        host.properties.insertWidget(host.properties.count() - 1, widget); // above the free space
    }
    m_soon.setSingleShot(true);
    m_soon.setInterval(SOON);
    connect(&m_soon, &QTimer::timeout, this, [this] {
        read();
        ask();
    });

    // The tool is not kept, as the parts stay to be looked at and picked while the panel is open.
    host.tools.build(u"job_setup"_s, [this, &tools = host.tools] {
        tools.endActive();
        m_host.workspaces.go(WorkspaceSwitch::Cam);
        open(m_jobs.isEmpty());
    }, [] {}, this);
    connect(m_bar, &CamBar::jobWanted, this, [this] { open(m_jobs.isEmpty()); });
    connect(m_bar, &CamBar::setupWanted, this, [this](const QString &flip) { run(u"add_setup"_s, {{u"job"_s, m_job}, {u"flip"_s, flip}}); });

    connect(m_overview, &JobOverview::setupWanted, this, [this] { open(m_jobs.isEmpty()); });
    connect(m_overview, &JobOverview::newWanted, this, [this] { open(true); });
    connect(m_overview, &JobOverview::deleteWanted, this, [this] { run(u"delete_job"_s, {{u"job"_s, m_job}}); });
    connect(m_overview, &JobOverview::jobChosen, this, [this](const QString &job) {
        m_job = job;
        show();
    });
    auto &setups = m_overview->setups();
    connect(&setups, &SetupTree::setupChosen, this, &CamMode::showBlank);
    connect(&setups, &SetupTree::moveWanted, this, [this](const QString &operation, int to) { run(u"move_operation"_s, {{u"operation"_s, operation}, {u"to"_s, to}}); });
    connect(&setups, &SetupTree::onWanted, this, [this](const QString &operation, bool on) { run(u"change_operation"_s, {{u"operation"_s, operation}, {u"on"_s, on}}); });
    connect(&setups, &SetupTree::deleteOperationWanted, this, [this](const QString &operation) { run(u"delete_operation"_s, {{u"operation"_s, operation}}); });
    connect(&setups, &SetupTree::deleteSetupWanted, this, [this](const QString &setup) { run(u"delete_setup"_s, {{u"setup"_s, setup}}); });

    connect(m_panel, &JobPanel::edited, this, &CamMode::ask);
    connect(m_panel, &JobPanel::accepted, this, &CamMode::accept);
    connect(m_panel, &JobPanel::cancelled, this, &CamMode::close);
    connect(m_panel, &JobPanel::pickingChanged, this, [this] {
        m_layer->setClick(m_panel->isPicking() ? BlankLayer::Click::AnyPoint : BlankLayer::Click::Corners);
        announce();
    });
    connect(m_layer, &BlankLayer::zeroWanted, this, &CamMode::setZero);
    connect(m_machines, &MachineLibrary::changed, this, [this] {
        m_panel->setMachines(m_machines->machines());
        m_soon.start();
    });
    connect(&host.library.stocks(), &StockLibrary::read, this, &CamMode::offerStocks);
    connect(&host.workspaces, &WorkspaceSwitch::shown, this, [this] {
        read();
        show();
    });
    connect(&host.selection, &Selection::changed, this, [this] { announce(); });
    const auto soon = [this] {
        if (isShown())
            m_soon.start();
    };
    for (const auto changed : {&Project::changed, &Project::opened, &Project::unitsChanged, &Project::rebuildMoved})
        connect(&host.project, changed, this, soon);
    connect(&host.project, &Project::bodiesChanged, this, soon);
    host.onNarrowChanged([this] { m_isRailOpened = m_isSettingUp && m_host.openProperties(true); });
    m_panel->setMachines(m_machines->machines());
    join(host.modes);
}

CamMode::~CamMode() {
    delete m_bar.data(); // the window may be deleting them already
    delete m_overview.data();
    delete m_panel.data();
}

bool CamMode::isShown() const { return !m_host.project.isClosed() && m_host.workspaces.workspace() == WorkspaceSwitch::Cam; }

bool CamMode::isReading() const { return m_soon.isActive() || m_reader.isRunning() || m_planner.isRunning(); }

JobPanel &CamMode::panel() const { return *m_panel; }

JobOverview &CamMode::overview() const { return *m_overview; }

QWidget *CamMode::bar() const { return m_bar; }

bool CamMode::wantsEscape() const { return isShown() && m_isSettingUp; }

const CamJob *CamMode::job() const {
    const auto found = std::ranges::find(m_jobs, m_job, &CamJob::id);
    return found == m_jobs.end() ? nullptr : &*found;
}

void CamMode::projectStarted() {
    m_jobs.clear();
    m_job.clear();
    close();
    show();
}

void CamMode::workspaceLeft() {
    m_reader.cancel();
    m_soon.stop();
    close();
}

/** While the model is rebuilt the core refuses, and the project says when it is done. */
void CamMode::read() {
    if (!isShown())
        return;
    QJsonArray machines;
    for (const auto &machine : m_machines->machines())
        machines.append(machine.read);
    m_reader.read({{u"machines"_s, machines}});
}

void CamMode::ask() {
    if (isShown() && m_isSettingUp)
        m_planner.read(m_panel->question());
}

void CamMode::take(const QJsonObject &answer) {
    if (!answer.contains("jobs"_L1))
        return;
    m_jobs.clear();
    for (const auto &one : answer["jobs"_L1].toArray())
        m_jobs << CamJob::from(one.toObject());
    if (m_jobs.isEmpty())
        m_job.clear();
    else if (std::exchange(m_isNew, false) || !job())
        m_job = m_jobs.last().id;
    show();
}

void CamMode::show() {
    if (!m_bar || !m_overview || !m_panel)
        return;
    const bool isOn = isShown();
    m_bar->showJob(job() != nullptr);
    m_overview->showJobs(m_jobs, m_job);
    m_overview->setVisible(isOn && !m_isSettingUp);
    m_panel->setVisible(isOn && m_isSettingUp);
    showBlank();
    announce();
}

/** The blank of the job that is being set up, else that of the job as the chosen setup has it. */
void CamMode::showBlank() {
    if (m_isSettingUp) {
        m_layer->showBlank(BlankPlace::from(m_plan["box"_L1].toObject(), m_plan["frame"_L1].toObject()), m_plan["fit"_L1].toString() == "large"_L1,
                           m_plan["size"_L1].toString());
        return;
    }
    const auto *shown = job();
    if (!shown || shown->setups.isEmpty()) {
        m_layer->showBlank({});
        return;
    }
    const auto chosen = std::ranges::find(shown->setups, m_overview->setups().setup(), &CamSetup::id);
    const auto &setup = chosen == shown->setups.end() ? shown->setups.first() : *chosen;
    m_layer->showBlank(setup.place, shown->isTooLarge, shown->size);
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
    m_refused.clear();
    m_plan = {};
    m_isSettingUp = true;
    m_machines->readAgain();
    offerStocks();
    m_panel->setMachines(m_machines->machines());
    if (const auto *shown = isNew ? nullptr : job())
        m_panel->edit(*shown);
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
    if (!std::exchange(m_isSettingUp, false))
        return;
    m_planner.cancel();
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
    if (!run(isNew ? u"add_job"_s : u"change_job"_s, m_panel->arguments())) {
        m_panel->refuse(m_refused);
        return;
    }
    m_isNew = isNew;
    close();
}

bool CamMode::run(const QString &type, const QJsonObject &args) {
    const bool isDone = m_host.project.execute(commandText(type, args, newId()));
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
    if (!m_refused.isEmpty() && !m_isSettingUp)
        return m_refused;
    if (m_isSettingUp)
        return m_panel->isPicking() ? tr("Click the point on the blank where you touch off the bit") : tr("Click a corner of the blank to put the zero there, or drag the zero");
    return job() ? tr("Drag the zero to another corner of the blank, or change the job with Job setup") : tr("Click Job setup to choose the machine and the blank");
}

std::optional<QString> CamMode::name() const {
    if (!isShown() || (!m_isSettingUp && !m_host.selection.items().empty()))
        return {};
    return m_isSettingUp ? QString() : job() ? job()->name : tr("Machining");
}

std::optional<QString> CamMode::properties() const { return name() ? std::optional(QString()) : std::nullopt; }
