#include "model_selection_mode.h"

#include "camera_keys.h"
#include "project.h"
#include "selection.h"
#include "tool_register.h"

#include <QAction>
#include <QStringList>

#include <optional>

ModelSelectionMode::ModelSelectionMode(const ModeHost &host)
    : QObject(&host.owner), m_project(host.project), m_selection(host.selection), m_tools(host.tools), m_modes(host.modes) {
    joinLast(host.modes);
}

std::optional<QString> ModelSelectionMode::hint() const {
    if (const auto *tool = m_tools.action(m_tools.active())) {
        const auto needs = m_tools.needs(m_tools.active());
        return needs.isEmpty() ? tr("%1 is on · Esc ends it").arg(tool->iconText()) : tr("%1 · Esc ends %2").arg(needs, tool->iconText());
    }
    if (!m_project.features().isEmpty())
        return m_selection.items().empty() ? (MAC_KEYS ? tr("Click to select · Drag turns the view · Option + drag moves it · Shift + drag for a box")
                                                          : tr("Click to select · Drag turns the view · Alt + drag moves it · Shift + drag for a box"))
                                       : tr("Shift-click selects more · Esc selects nothing");
    return tr("Press S, then click a plane or a face to start a sketch"); // the first action of an empty project (SCR-HELP-01.S1)
}

bool ModelSelectionMode::hintFades() const { return !m_tools.active().isEmpty(); }

/** The features that are selected, each once. */
std::optional<QString> ModelSelectionMode::name() const {
    QStringList names;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            for (const auto &item : m_selection.items())
                if (feature.id == QString::fromStdString(item.body) && !names.contains(feature.name))
                    names << feature.name;
    return names.join(QStringLiteral(", "));
}

/** Asks to select something while the panel names nothing: not the tool, nor what the first mode with a name says. */
std::optional<QString> ModelSelectionMode::properties() const {
    QString named;
    if (const auto *tool = m_tools.action(m_tools.active()))
        named = tool->iconText(); // a tool wins over the name of a mode
    else
        for (const auto *mode : m_modes.all())
            if (auto said = mode->name()) {
                named = *said;
                break;
            }
    return named.isEmpty() ? tr("Select something to see its settings") : tr("No settings to change here yet");
}
