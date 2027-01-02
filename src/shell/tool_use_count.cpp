#include "tool_use_count.h"

#include "motion_hints.h"
#include "project.h"
#include "settings.h"
#include "tool_register.h"

#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

ToolUseCounter::ToolUseCounter(Project &project, Settings &settings, ToolRegister &tools, QObject *parent)
    : QObject(parent), m_settings(settings), m_tools(tools) {
    connect(&tools, &ToolRegister::activeChanged, this, &ToolUseCounter::begin);
    // The tool may end while its command is being done, as others hear of the change first.
    connect(&project, &Project::executing, this, [this] { m_running.emplace_back(m_tools.active(), m_start); });
    connect(&project, &Project::executed, this, [this](const QByteArray &command, bool isDone) {
        if (m_running.empty())
            return;
        const auto [tool, start] = m_running.back();
        m_running.pop_back();
        if (isDone)
            take(command, tool, start);
    });
    connect(&project, &Project::undone, this, [this] {
        if (m_last.steps == 0)
            return;
        ++m_last.undone;
        if (--m_last.steps == 0)
            count(-1);
    });
    connect(&project, &Project::redone, this, [this] {
        if (m_last.undone == 0)
            return;
        --m_last.undone;
        if (++m_last.steps == 1)
            count(1);
    });
    connect(&project, &Project::opened, this, [this] { m_last = {}; });
}

int ToolUseCounter::usesAtStart() const { return std::min(m_usesAtStart, m_settings.learnedUses(m_tools.active())); }

void ToolUseCounter::begin() {
    if (m_tools.active().isEmpty())
        return;
    ++m_start;
    m_usesAtStart = m_settings.learnedUses(m_tools.active());
}

void ToolUseCounter::take(const QByteArray &command, const QString &tool, int start) {
    const auto read = QJsonDocument::fromJson(command).object();
    const auto type = read["type"_L1].toString(), group = read["group"_L1].toString();
    QStringList keys;
    if (!tool.isEmpty())
        keys << tool;
    if (type == "add_idler_end"_L1)
        keys << MotionHints::BELT;
    if ((type == "insert_part"_L1 || type == "insert_instance"_L1) && command.contains(MotionHints::KIT))
        keys << MotionHints::SPACER;
    const bool isSame = !tool.isEmpty() && keys == m_last.keys && start == m_last.start && m_last.steps > 0;
    if (!isSame) {
        m_last = {.start = start, .keys = keys, .steps = keys.isEmpty() ? 0 : 1, .undone = 0, .group = group};
        count(1);
        return;
    }
    m_last.undone = 0;
    if (group.isEmpty() || group != m_last.group) // the commands of a group are one step of undo
        ++m_last.steps;
    m_last.group = group;
}

void ToolUseCounter::count(int by) {
    for (const auto &key : std::as_const(m_last.keys))
        m_settings.addLearnedUse(key, by);
}
