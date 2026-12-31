#include "simulation_desk.h"

#include "fit_places.h"
#include "screen_part.h"
#include "simulation_bar.h"
#include "simulation_layer.h"
#include "simulation_panel.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QBoxLayout>

#include <cmath>
#include <functional>
#include <numbers>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** Turns the camera when it looks at a setup from the side or from behind: the place of a finding would be hidden by the blank. */
void lookInto(Viewport &viewport, const render::Vec3 &up, const render::Vec3 &at) {
    constexpr double SEEN = 0.5;      // the cosine of 60 degrees
    constexpr double SLANT = 55;      // degrees above a setup that is cut from above or below
    constexpr double STRAIGHT = 0.7;  // so much of the direction is upright then
    auto camera = viewport.camera();
    if (render::dot(camera.back(), up) >= SEEN)
        return;
    const auto degrees = [](double radians) { return radians * 180 / std::numbers::pi; };
    if (std::abs(up.z) > STRAIGHT)
        camera.turn_to({.azimuth = camera.azimuth, .elevation = up.z > 0 ? SLANT : -SLANT}, at);
    else
        camera.turn_to({.azimuth = degrees(std::atan2(up.x, -up.y)), .elevation = 90 - SLANT}, at);
    viewport.setCamera(camera);
}

} // namespace

SimulationDesk::SimulationDesk(const ModeHost &host, std::function<QJsonArray()> machines, QObject *parent)
    : QObject(parent), m_host(host), m_machines(std::move(machines)), m_run(host.project, this),
      m_player(new SimulationPlayer([&viewport = host.viewport] { return viewport.wantsNoMotion(); }, this)),
      m_layer(new SimulationLayer(host.viewport, *m_player, this)), m_panel(new SimulationPanel), m_bar(new SimulationBar(*m_player)) {
    nameScreenPart(*m_panel, "SCR-CAM-03"_L1, tr("Simulation"));
    m_panel->hide();
    m_bar->hide();
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1);
    host.aboveView.insertWidget(host.aboveView.indexOf(&host.viewport) + 1, m_bar);

    connect(&m_run, &CamSimulation::changed, this, &SimulationDesk::take);
    connect(&m_run, &CamSimulation::progressed, this, [this] { m_panel->showProgress(m_run.progress()); });
    connect(m_panel, &SimulationPanel::simulateWanted, this, &SimulationDesk::simulate);
    connect(m_panel, &SimulationPanel::cancelWanted, this, &SimulationDesk::cancel);
    connect(m_panel, &SimulationPanel::closeWanted, this, &SimulationDesk::closeWanted);
    connect(m_panel, &SimulationPanel::postWanted, this, &SimulationDesk::postWanted);
    connect(m_panel, &SimulationPanel::findingWanted, this, &SimulationDesk::goTo);
    connect(&m_bar->scrubber(), &SimulationScrubber::findingWanted, this, &SimulationDesk::goTo);
}

SimulationDesk::~SimulationDesk() {
    delete m_panel.data(); // the window may be deleting them already
    delete m_bar.data();
}

bool SimulationDesk::isOutOfDate() const { return m_job && m_run.job() == m_job->id && m_run.result().isComplete && m_run.result().key != m_job->key; }

bool SimulationDesk::canPlay() const { return m_job && m_player->isShown() && m_run.job() == m_job->id; }

// trace: R-CAM-020.C11, R-CAM-020.C12, SCR-CAM-03.S1
void SimulationDesk::simulate() {
    if (!m_job || !m_job->noSimulation.isEmpty() || m_run.isRunning() || (canPlay() && !isOutOfDate()))
        return refresh();
    m_run.start(m_job->id, m_machines());
}

/** A run began, ended or was stopped. */
void SimulationDesk::take() {
    m_layer->mark({});
    if (m_run.simulation())
        m_player->show(m_run.simulation(), m_run.result());
    else
        m_player->clear();
    m_panel->choose(-1);
    refresh();
    emit changed();
}

void SimulationDesk::clear() {
    m_run.clear();
    m_player->clear();
    m_layer->mark({});
    m_job.reset();
}

void SimulationDesk::show(const CamJob *job, bool isOn) {
    m_job = job ? std::optional(*job) : std::nullopt;
    m_isOn = isOn && job;
    refresh();
}

// trace: SCR-CAM-03.S1, S2, S3, S4, S5
void SimulationDesk::refresh() {
    if (!m_panel || !m_bar)
        return;
    const bool isOld = isOutOfDate(), isPlayable = canPlay();
    if (!m_isOn || isOld)
        m_player->pause();
    if (isOld)
        m_layer->mark({});
    m_layer->setFaded(isOld);
    m_layer->setOn(m_isOn && isPlayable);
    m_bar->setVisible(m_isOn && isPlayable);
    m_bar->setEnabled(!isOld);
    if (m_job) {
        const bool isMine = m_run.job() == m_job->id;
        m_panel->show({.isRunning = isMine && m_run.isRunning(), .progress = m_run.progress(), .reason = isMine ? m_run.reason() : QString(), .cannot = m_job->noSimulation,
                       .cannotPost = m_job->noPost, .isOutOfDate = isOld, .result = isMine && m_run.result().isComplete ? &m_run.result() : nullptr});
    }
    m_panel->setVisible(m_isOn);
}

// trace: R-CAM-020.C13, SCR-CAM-03.I2
void SimulationDesk::goTo(int finding) {
    if (!canPlay() || isOutOfDate() || finding < 0 || finding >= m_run.result().findings.size())
        return;
    const auto wanted = m_run.result().findings[finding]; // what follows may change the list
    m_player->pause();
    m_player->seek(wanted.moment);
    m_layer->mark(wanted);
    m_panel->choose(finding);
    for (const auto &setup : m_run.result().setups)
        if (setup.id == wanted.setup)
            lookInto(m_host.viewport, setup.up, wanted.at);
    zoomTo(m_host.viewport, {.low = wanted.around.low, .high = wanted.around.high});
    emit operationWanted(wanted.operation);
}
