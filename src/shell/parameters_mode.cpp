#include "parameters_mode.h"

#include "parameters_panel.h"
#include "tool_register.h"
#include "viewport.h"

ParametersMode::ParametersMode(const ModeHost &host) {
    setParent(&host.owner);
    const auto id = QStringLiteral("parameters");
    auto *panel = new ParametersPanel(host.project, host.selection, host.viewport, host.viewport.drawsIntoWindow());
    m_panel = panel;
    auto &tools = host.tools;
    if (!tools.action(id))
        tools.add(id, tr("Parameters"), ToolRegister::Nothing | ToolRegister::Face | ToolRegister::Edge | ToolRegister::Vertex | ToolRegister::Body);
    tools.build(id, [panel] { panel->open(); }, [panel] { panel->close(); }, panel);
    connect(panel, &ParametersPanel::doneWanted, &tools, &ToolRegister::endActive);
    join(host.modes);
}

QWidget *ParametersMode::overView() const { return m_panel; }
