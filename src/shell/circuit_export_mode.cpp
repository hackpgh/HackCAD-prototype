#include "circuit_export_mode.h"

#include "project.h"
#include "project_files.h"
#include "viewport.h"

#include <QAction>
#include <QFileDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QWidget>

#include <optional>

namespace {

const QString ENTRY = QStringLiteral("export-circuit");

} // namespace

CircuitExportMode::CircuitExportMode(const ModeHost &host)
    : m_project(host.project), m_settings(host.settings), m_viewport(host.viewport), m_ask([this] { return askFile(); }),
      m_action(new QAction(tr("Export c&ircuit…"), this)) {
    setParent(&host.owner);
    m_action->setObjectName(QStringLiteral("fileExportCircuit"));
    m_action->setMenuRole(QAction::NoRole);
    connect(m_action, &QAction::triggered, this, &CircuitExportMode::exportNow);
    connect(&m_project, &Project::opened, this, &CircuitExportMode::follow);
    connect(&m_project, &Project::changed, this, &CircuitExportMode::follow);
    follow();
    join(host.modes);
}

void CircuitExportMode::follow() {
    const auto view = m_project.isClosed() ? std::nullopt : m_project.query(QStringLiteral("netlist"));
    const auto netlist = view ? QJsonDocument::fromJson(*view).object() : QJsonObject();
    m_electronics = netlist.value(QLatin1String("electronics")).toBool();
    m_reason = netlist.value(QLatin1String("parts")).toArray().isEmpty() ? tr("The circuit has no parts yet.") : QString();
    m_action->setVisible(m_electronics);
    m_action->setEnabled(m_electronics && m_reason.isEmpty());
    m_action->setToolTip(m_reason.isEmpty() ? tr("Save the circuit as a file for HackBench") : m_reason);
}

QList<SearchEntry> CircuitExportMode::searchEntries() const {
    if (!m_electronics)
        return {};
    return {SearchEntry{.id = ENTRY,
                        .name = tr("Export circuit"),
                        .line = tr("Save the circuit as a .json file for HackBench, to simulate it"),
                        .otherNames = {tr("HackBench"), tr("Netlist"), tr("Simulate"), tr("JSON")},
                        .key = {},
                        .place = tr("File"),
                        .picture = {},
                        .reason = m_reason}};
}

bool CircuitExportMode::useEntry(const QString &id) {
    if (id != ENTRY)
        return false;
    exportNow();
    return true;
}

QList<ModeMenuItem> CircuitExportMode::menuItems() const { return {{QStringLiteral("fileMenu"), m_action}}; }

QString CircuitExportMode::askFile() const {
    const auto name = m_project.name().isEmpty() ? tr("circuit") : m_project.name();
    return QFileDialog::getSaveFileName(m_viewport.window(), tr("Export circuit"), ProjectFiles::folderOf(m_project, m_settings) + QLatin1Char('/') + name +
                                                                             QStringLiteral(".json"),
                                        tr("Circuit files for HackBench (*.json)"));
}

bool CircuitExportMode::exportNow() {
    m_problem.clear();
    if (!m_electronics || !m_reason.isEmpty())
        return false;
    const auto path = m_ask();
    if (path.isEmpty())
        return false;
    if (m_project.exportCircuit(path, &m_problem))
        return true;
    auto *box = new QMessageBox(QMessageBox::Warning, tr("Export circuit"), tr("The circuit could not be saved."), QMessageBox::Ok,
                               m_viewport.window());
    box->setInformativeText(m_problem);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
    return false;
}
