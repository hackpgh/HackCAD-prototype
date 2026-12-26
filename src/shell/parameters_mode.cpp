#include "parameters_mode.h"

#include "export_mode.h"
#include "parameters.h"
#include "parameters_panel.h"
#include "project.h"
#include "selection.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "sketch_rules.h"
#include "stock_mode.h"
#include "tool_register.h"
#include "value_dialog.h"
#include "variants_page.h"
#include "variants_show.h"
#include "viewport.h"

#include <algorithm>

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
    auto *show = new VariantsShow(host.viewport, panel->pictures(), this);
    connect(&panel->variants(), &VariantsPage::showAllWanted, show, &VariantsShow::setShowing);
    auto &modes = host.modes;
    connect(&panel->variants(), &VariantsPage::batchWanted, this, [&modes] {
        if (auto *exporting = modes.find<ExportMode>())
            exporting->openBatch();
    });
    // Queued: the panel, with the button that was pressed, goes away.
    connect(panel, &ParametersPanel::stockWanted, this, [&modes, &tools](const QString &stock) {
        tools.endActive();
        if (auto *shown = modes.find<StockMode>())
            shown->showStock(stock);
    }, Qt::QueuedConnection);
    // Queued: what asks for a place may be a part of what goes away when it is shown.
    connect(&host.project, &Project::placeWanted, this, [this, host](const QString &wanted, const QString &field) { showPlace(host, wanted, field); },
            Qt::QueuedConnection);
    join(host.modes);
}

/**
 * Shows where a value is used, R-PRM-008 C3: the row of a parameter, the rule of a sketch, or a feature. A sketch that is open keeps
 * the tools, so the value of a parameter is asked for over it, and it stays open.
 */
void ParametersMode::showPlace(const ModeHost &host, const QString &id, const QString &field) {
    const auto parameters = readParameters(host.project);
    if (std::ranges::any_of(parameters, [&](const ParameterShown &one) { return one.id == id; })) {
        if (!host.tools.held().isEmpty()) {
            const QRect view(host.viewport.mapToGlobal(QPoint()), host.viewport.size());
            changeParameter(host.project, id, host.viewport, QRect(view.center(), QSize(1, 1)));
            return;
        }
        host.showModel();
        host.tools.start(QStringLiteral("parameters"));
        if (m_panel)
            m_panel->showParameter(id);
        return;
    }
    host.showModel();
    if (auto *stock = host.modes.find<StockMode>(); stock && readStocks(host.project).find(id)) { // the milled size of a board
        stock->showStock(id);
        return;
    }
    const auto *sketching = host.modes.find<SketchPart>();
    auto *mode = sketching ? &sketching->mode() : nullptr;
    const bool isSketch = readSketch(host.project, id).has_value();
    if (mode && mode->sketch() && mode->sketch()->id != id)
        mode->finish();
    if (!isSketch || !mode) {
        host.selection.set({{id.toStdString(), render::Kind::body, 0}});
        return;
    }
    mode->open(id);
    mode->rules().choose(field);
}

QWidget *ParametersMode::overView() const { return m_panel; }
