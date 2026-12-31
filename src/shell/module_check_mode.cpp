#include "module_check_mode.h"

#include "board_mode.h"
#include "fit_places.h"
#include "joint_ghost.h"
#include "project.h"
#include "selection.h"
#include "sketch_command.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>

#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

ModuleCheckMode::ModuleCheckMode(const ModeHost &host, const BoardMode &boards)
    : QObject(&host.owner), m_host(host), m_panel(new ModuleCheckPanel(host.project, host.properties.parentWidget())),
      m_reader(host.project, u"design_check"_s, [this](const QJsonObject &answer) { take(answer); }) {
    host.properties.insertWidget(host.properties.count() - 1, m_panel);
    m_panel->hide();
    connect(&boards, &BoardMode::modulesWanted, this, &ModuleCheckMode::open);
    connect(&host.tools, &ToolRegister::activeChanged, this, [this] {
        if (m_host.tools.active() != "design_check"_L1)
            close();
    });
    connect(m_panel, &ModuleCheckPanel::closeWanted, this, &ModuleCheckMode::escape);
    connect(m_panel, &ModuleCheckPanel::runWanted, this, &ModuleCheckMode::check);
    connect(m_panel, &ModuleCheckPanel::chosen, this, &ModuleCheckMode::show);
    connect(m_panel, &ModuleCheckPanel::confirmed, this, [this](const QString &battery, const QStringList &points) {
        m_host.project.execute(commandText(u"confirm_battery"_s, {{u"feature"_s, battery}, {u"points"_s, QJsonArray::fromStringList(points)}}, {}));
    });
    const auto age = [this] {
        if (!m_isOpen)
            return;
        m_changed = true;
        if (!m_reader.isRunning())
            m_panel->showState(ModuleCheckPanel::State::outOfDate);
    };
    connect(&host.project, &Project::changed, this, age);
    connect(&host.project, &Project::bodiesChanged, this, age);
    host.onNarrowChanged([this] { m_opened = m_isOpen && m_host.openProperties(true); });
    join(host.modes);
}

void ModuleCheckMode::open() {
    m_isOpen = true;
    m_opened = m_host.openProperties(true);
    m_panel->show();
    check();
    announce();
}

void ModuleCheckMode::close() {
    if (!std::exchange(m_isOpen, false))
        return;
    m_reader.cancel();
    m_panel->hide();
    if (std::exchange(m_opened, false))
        m_host.openProperties(false);
    announce();
}

void ModuleCheckMode::check() {
    m_changed = false;
    m_panel->showState(m_reader.read({}) ? ModuleCheckPanel::State::running : ModuleCheckPanel::State::failed);
}

void ModuleCheckMode::take(const QJsonObject &answer) {
    if (!m_isOpen)
        return;
    if (answer.isEmpty()) {
        m_panel->showState(ModuleCheckPanel::State::failed);
        return;
    }
    m_panel->showRows(answer);
    if (m_changed) // while it ran
        m_panel->showState(ModuleCheckPanel::State::outOfDate);
}

// trace: SCR-ELEC-09.I2
void ModuleCheckMode::show(const QJsonObject &row) {
    if (const auto feature = row["feature"_L1].toString(); !feature.isEmpty())
        m_host.selection.set({render::Item{.body = feature.toStdString(), .kind = render::Kind::body, .number = 0}});
    if (!row.contains("at"_L1)) // it is only in the circuit
        return;
    const auto at = vectorIn(row["at"_L1]);
    zoomTo(m_host.viewport, {at, at});
}

std::optional<QString> ModuleCheckMode::hint() const {
    if (!m_isOpen)
        return {};
    return tr("Click a row to see its place · Esc closes the check");
}

std::optional<QString> ModuleCheckMode::name() const {
    if (!m_isOpen)
        return {};
    return tr("Design check");
}

std::optional<QString> ModuleCheckMode::properties() const { return m_isOpen ? std::optional(QString()) : std::nullopt; }

void ModuleCheckMode::escape() {
    close();
    m_host.tools.endActive();
}
