#include "circuit_tool.h"

#include "board_words.h"
#include "library_parts.h"
#include "library_rail.h"
#include "preset_row.h"
#include "project.h"
#include "read_soon.h"
#include "sketch_command.h"
#include "tool_register.h"

#include <optional>

using namespace Qt::StringLiterals;

namespace {

constexpr int SOON = 60; ///< In ms.

} // namespace

CircuitTool::CircuitTool(const ModeHost &host, const QString &id, const QString &title, QTableWidget *table, PresetRow &presets, QWidget *panel)
    : m_host(host), m_id(id), m_title(title), m_table(*table), m_presets(presets), m_below(host, title, table, panel) {
    setParent(&host.owner);
    m_soon.setSingleShot(true);
    m_soon.setInterval(SOON);
    connect(&m_soon, &QTimer::timeout, this, [this] { read(); });
    readSoonAfterChanges(host.project, *this, m_soon);
    connect(&host.project, &Project::changed, this, [this] { m_presets.tellNote({}); });
    connect(&host.project, &Project::noticed, this, [this](const QStringList &notices) { // comes after changed()
        if (isShown())
            m_presets.tellNote(notices.join(u' '));
    });
    connect(&presets, &PresetRow::libraryWanted, this, [this](const QString &part) {
        const auto &parts = m_host.library.parts();
        const auto *known = parts ? parts->part(part) : nullptr;
        m_host.library.openShelf(u"all"_s, known ? known->name : QString());
    });
}

void CircuitTool::start() {
    m_host.tools.build(m_id, [this] { open(); }, [this] { close(); }, this);
    join(m_host.modes);
}

bool CircuitTool::awaits() const { return m_soon.isActive() || m_presets.isReading(); }

void CircuitTool::open() {
    m_host.showModel();
    m_below.show();
    turned(true);
    read();
    announce();
}

void CircuitTool::close() {
    m_soon.stop();
    m_below.hide();
    m_presets.clear();
    turned(false);
    announce();
}

void CircuitTool::end() {
    if (isShown())
        m_host.tools.endActive();
}

void CircuitTool::escape() { end(); }

std::optional<QString> CircuitTool::name() const { return isShown() ? std::optional(m_title) : std::nullopt; }

std::optional<QString> CircuitTool::properties() const { return isShown() ? std::optional(QString()) : std::nullopt; }

bool CircuitTool::execute(const QString &type, const QJsonObject &args, const QString &group) {
    return m_host.project.execute(commandText(type, args, group.isEmpty() ? newId() : group));
}

QString CircuitTool::problem() const { return board_words::withoutCode(m_host.project.problem()); }
