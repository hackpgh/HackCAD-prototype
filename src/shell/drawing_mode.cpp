#include "drawing_mode.h"

#include "dimension_tool.h"
#include "drawing_bar.h"
#include "drawing_page.h"
#include "export_mode.h"
#include "face_tool.h"
#include "hole_tool.h"
#include "interface_scale.h"
#include "new_sheet_dialog.h"
#include "plan_set_dialog.h"
#include "project.h"
#include "project_types.h"
#include "screen_part.h"
#include "section_tool.h"
#include "selection.h"
#include "sheet_dimensions.h"
#include "sheet_holes.h"
#include "sheet_import.h"
#include "sheet_paper.h"
#include "sheet_symbols.h"
#include "sheet_tolerance.h"
#include "sketch_canvas.h"
#include "sketch_command.h"
#include "step_edit.h"
#include "symbol_properties.h"
#include "tool_register.h"
#include "turned_parts.h"
#include "turning_template_dialog.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QJsonArray>
#include <QJsonValue>
#include <QLabel>

#include <algorithm>
#include <cmath>
#include <optional>

using Qt::StringLiterals::operator""_s;

DrawingMode::DrawingMode(const ModeHost &host) : m_host(host), m_project(host.project), m_selection(host.selection), m_workspaces(host.workspaces) {
    setParent(&host.owner);
    m_page = new DrawingPage(host.project, host.viewport, host.viewport.drawsIntoWindow());
    m_tool = new DimensionTool(host.project, *m_page);
    m_sections = new SectionTool(host.project, *m_page);
    m_holes = new HoleTool(host.project, *m_page);
    m_faces = new FaceTool(host.project, *m_page);
    m_import = new SheetImport(host.project, *m_page);
    m_bar = new DrawingBar;
    host.addBar(m_bar);
    m_properties = makeProperties();
    m_properties->hide();
    host.properties.insertWidget(host.properties.count() - 1, m_properties); // above the free space
    m_tolerance = new SheetTolerance(host, *m_page);
    m_symbols = new SymbolProperties(host, *m_page, *m_faces);
    connect(&host.workspaces, &WorkspaceSwitch::shown, this, [this](WorkspaceSwitch::Workspace workspace) {
        if (m_page)
            m_page->showPage(workspace == WorkspaceSwitch::Drawing);
        showTools();
        showProperties();
        announce();
    });
    connect(m_page, &DrawingPage::newSheetWanted, this, &DrawingMode::newSheet);
    connect(m_bar, &DrawingBar::toolWanted, this, &DrawingMode::useTool);
    connect(m_bar, &DrawingBar::importWanted, m_import, [this] {
        m_problem.clear();
        stopTools();
        m_import->start();
    });
    connect(m_bar, &DrawingBar::exportWanted, this, [this] {
        stopTools();
        if (auto *exporting = m_host.modes.find<ExportMode>())
            exporting->openPdf();
    });
    connect(m_bar, &DrawingBar::templateWanted, this, &DrawingMode::openTemplate);
    connect(m_bar, &DrawingBar::plansWanted, this, [this] { openPlans(); });
    host.tools.worksAnywhere(u"print_plans"_s); // a dialog, also for the drawing that is open
    host.tools.build(u"print_plans"_s, [this, &tools = host.tools] {
        tools.endActive(); // it is done with the dialog
        openPlans();
    }, [] {}, this);
    connect(&host.project, &Project::changed, this, &DrawingMode::showTools);
    connect(&m_page->paper(), &SheetPaper::removeWanted, this, &DrawingMode::remove);
    connect(&m_page->paper(), &SheetPaper::removeSymbolWanted, this, &DrawingMode::removeSymbol);
    connect(&m_page->paper(), &SheetPaper::openWanted, this, &DrawingMode::openSource);
    const auto show = [this] {
        showTools();
        showProperties();
        announce();
    };
    connect(m_tool, &DimensionTool::changed, this, show);
    connect(m_sections, &SectionTool::changed, this, show);
    connect(m_holes, &HoleTool::changed, this, show);
    connect(m_faces, &FaceTool::changed, this, show);
    connect(m_import, &SheetImport::changed, this, show);
    connect(m_page, &DrawingPage::shownChanged, this, show);
    connect(&m_page->paper(), &SheetPaper::selectedChanged, this, [this, show] {
        m_problem.clear();
        m_import->forgetMessage();
        show(); // the page announced the choice while the message still stood
    });
    join(host.modes);
}

/** Scale, hidden lines, tangent edges and reference bodies of the chosen view (E7). */
QWidget *DrawingMode::makeProperties() {
    auto *box = new QWidget;
    nameScreenPart(*box, QLatin1StringView("SCR-DRAW-01.E7"), tr("View properties"));
    m_scale = new QComboBox;
    m_scale->setObjectName(u"viewScale"_s);
    m_scale->setAccessibleName(tr("Scale"));
    m_hidden = new QCheckBox(tr("Hidden lines"));
    m_hidden->setObjectName(u"viewHidden"_s);
    m_smooth = new QCheckBox(tr("Tangent edges"));
    m_smooth->setObjectName(u"viewSmooth"_s);
    m_refs = new QCheckBox(tr("Reference bodies"));
    m_refs->setObjectName(u"viewRefs"_s);
    auto *layout = new QFormLayout(box);
    setScaledMargins(*layout, 0);
    layout->addRow(tr("Scale"), m_scale);
    layout->addRow(m_hidden);
    layout->addRow(m_smooth);
    layout->addRow(m_refs);
    connect(m_scale, &QComboBox::activated, this, [this](int index) { setView(u"scale"_s, m_scale->itemData(index).toDouble()); });
    connect(m_hidden, &QCheckBox::clicked, this, [this](bool on) { setView(u"hidden"_s, on); });
    connect(m_smooth, &QCheckBox::clicked, this, [this](bool on) { setView(u"smooth"_s, on); });
    connect(m_refs, &QCheckBox::clicked, this, [this](bool on) { setView(u"refs"_s, on); });
    return box;
}

void DrawingMode::setView(const QString &setting, const QJsonValue &value) {
    if (m_page && !m_page->paper().selected().isEmpty())
        m_page->send(u"set_view"_s, {{u"view"_s, m_page->paper().selected()}, {setting, value}});
}

/** Shows the chosen view's settings, or nothing when no view is chosen. */
void DrawingMode::showProperties() {
    m_tolerance->showChosen(isOpen() && !toolIsOn());
    m_symbols->showNow(isOpen());
    const auto kind = isOpen() && m_page ? m_page->paper().selected() : QString();
    m_properties->setVisible(!kind.isEmpty());
    if (kind.isEmpty())
        return;
    QJsonObject view;
    for (const auto &value : m_page->paper().sheet()[u"views"].toArray())
        if (value.toObject()[u"kind"].toString() == kind)
            view = value.toObject();
    const QSignalBlocker scale(m_scale), hidden(m_hidden), smooth(m_smooth), refs(m_refs);
    m_scale->clear();
    for (const auto &value : m_page->paper().sheet()[u"scales"].toArray()) {
        const auto one = value.toObject();
        m_scale->addItem(one[u"text"].toString(), one[u"scale"].toDouble());
        if (std::abs(one[u"scale"].toDouble() - view[u"scale"].toDouble()) < 1e-9)
            m_scale->setCurrentIndex(m_scale->count() - 1);
    }
    if (std::abs(m_scale->currentData().toDouble() - view[u"scale"].toDouble()) > 1e-9) { // a detail at twice a scale that is not in the list
        m_scale->addItem(view[u"scaleText"].toString(), view[u"scale"].toDouble());
        m_scale->setCurrentIndex(m_scale->count() - 1);
    }
    m_hidden->setChecked(view[u"hidden"].toBool());
    m_smooth->setChecked(view[u"smooth"].toBool());
    m_refs->setChecked(view[u"refs"].toBool());
}

bool DrawingMode::isOpen() const { return m_workspaces.workspace() == WorkspaceSwitch::Drawing; }

QWidget *DrawingMode::overView() const { return m_page; }

QWidget *DrawingMode::bar() const { return m_bar; }

void DrawingMode::showTools() {
    if (m_page) {
        m_bar->showPlans(hasPlans());
        m_bar->showTools(!m_page->sheet().isEmpty(), toolOn(), m_import->isRunning(), turned_parts::any(m_project));
    }
}

DrawingBar::Tool DrawingMode::toolOn() const {
    if (m_tool->isOn())
        return DrawingBar::Tool::Dimension;
    if (m_sections->isOn())
        return m_sections->kind() == SectionTool::Section ? DrawingBar::Tool::Section : DrawingBar::Tool::Detail;
    if (m_holes->isOn() && !m_holes->isForOrigin())
        return DrawingBar::Tool::HoleTable;
    if (m_faces->purpose() == FaceTool::Purpose::Finish)
        return DrawingBar::Tool::Finish;
    if (m_faces->purpose() == FaceTool::Purpose::Tolerance)
        return DrawingBar::Tool::Tolerance;
    return DrawingBar::Tool::None;
}

/** Whether a tool has the clicks on the paper, one without a button included. */
bool DrawingMode::toolIsOn() const { return toolOn() != DrawingBar::Tool::None || m_holes->isOn() || m_faces->isOn(); }

void DrawingMode::stopTools() {
    m_tool->stop();
    m_sections->stop();
    m_holes->stop();
    m_faces->stop();
}

void DrawingMode::useTool(DrawingBar::Tool tool) {
    m_problem.clear();
    m_import->forgetMessage();
    const auto was = toolOn();
    const auto view = m_page->paper().selected(); // which a tool that starts lets go
    stopTools();
    if (tool != was) {
        if (tool == DrawingBar::Tool::Dimension)
            m_tool->start();
        else if (tool == DrawingBar::Tool::HoleTable)
            m_holes->start(view);
        else if (tool == DrawingBar::Tool::Finish)
            m_faces->startFinish();
        else if (tool == DrawingBar::Tool::Tolerance)
            m_faces->startTolerance();
        else
            m_sections->start(tool == DrawingBar::Tool::Section ? SectionTool::Section : SectionTool::Detail);
    }
    showTools(); // the button, also when nothing began
}

std::optional<QString> DrawingMode::hint() const {
    if (!isOpen() || !m_page)
        return {};
    if (m_page->sheetCount() == 0 && m_problem.isEmpty())
        return tr("No drawings yet · Click New sheet to draw a part");
    if (m_tool->isOn())
        return m_tool->hint();
    if (m_sections->isOn())
        return m_sections->hint();
    if (m_holes->isOn())
        return m_holes->hint();
    if (m_faces->isOn())
        return m_faces->hint();
    if (!m_problem.isEmpty())
        return m_problem;
    if (m_import->isRunning())
        return tr("Looking for room for the sizes of the model…");
    if (!m_import->message().isEmpty())
        return m_import->message();
    if (const auto dimension = m_page->paper().chosenDimension(); !dimension.isEmpty()) {
        if (dimension[u"state"].toString() != u"ok"_s)
            return dimensionMessage(dimension);
        return dimension[u"sources"].toArray().isEmpty()
                   ? tr("Drag the label to move it · Delete removes the dimension")
                   : tr("Drag the label to move it · Double-click it to change the size in the model · Delete removes the dimension");
    }
    if (const auto table = m_page->paper().chosenTable(); !table.isEmpty()) {
        const auto message = tableMessage(table);
        return message.isEmpty() ? tr("Drag the table to move it · Point at a row to see its hole · Delete removes the table") : message;
    }
    if (const auto symbol = m_page->paper().chosenSymbol(); !symbol.isEmpty()) {
        if (const auto message = symbolMessage(symbol); !message.isEmpty())
            return message;
        if (isFrame(symbol))
            return tr("Drag the frame to move it · Change it in the properties · Delete removes the tolerance");
        return symbol[u"kind"].toString() == u"finish"_s ? tr("Choose another finish in the properties · Delete removes the mark from the face")
                                                        : tr("Other faces are measured from this one · Delete removes the letter");
    }
    if (!m_page->paper().selected().isEmpty())
        return tr("Drag the view: it stays in line with the view it comes from · Hold Alt to move it freely");
    if (!depthToShow().isEmpty())
        return tr("This part has hidden depths");
    return tr("Click a view to set it, drag it to move it · Click a cell of the title block to type in it");
}

bool DrawingMode::hintIsNeeded() const {
    return isOpen() && m_page && (toolIsOn() || !m_problem.isEmpty() || !m_import->message().isEmpty() || !choices().isEmpty());
}

/** Whether nothing else is going on or being said on the sheet, so that the hint bar may offer something. */
bool DrawingMode::isAsking() const {
    return isOpen() && m_page && !toolIsOn() && m_problem.isEmpty() && m_import->message().isEmpty() && !m_import->isRunning();
}

/** The line of a section through a pocket whose depth the sheet does not show, while nothing is chosen (E5, R-DRW-007). */
QJsonObject DrawingMode::depthToShow() const {
    const auto &paper = m_page->paper();
    return isAsking() && paper.selected().isEmpty() && paper.selectedDimension().isEmpty() && paper.selectedTable().table.isEmpty() && paper.chosenSymbol().isEmpty()
               ? paper.sheet()[u"hiddenDepth"].toObject() : QJsonObject();
}

/**
 * For a dimension that lost its edge, or may have (S3): another edge, away with it, or it is still the one. For a sheet that does not
 * show a depth (E5): a section there, or not on this sheet.
 */
QStringList DrawingMode::choices() const {
    if (!isAsking())
        return {};
    if (!depthToShow().isEmpty())
        return {tr("Add a section"), tr("Not on this sheet")};
    if (const auto table = m_page->paper().chosenTable(); table[u"state"].toString() == u"ok"_s)
        return table[u"picked"].toBool() ? QStringList{tr("Measure from another point"), tr("Measure from the lower left corner")}
                                         : QStringList{tr("Measure from another point")};
    if (const auto symbol = m_page->paper().chosenSymbol(); !symbol.isEmpty()) {
        if (isRight(symbol))
            return {};
        const auto letter = missingDatum(symbol);
        return {letter.isEmpty() ? tr("Pick another face") : tr("Pick a face for datum %1").arg(letter), tr("Remove")};
    }
    const auto state = m_page->paper().chosenDimension()[u"state"].toString();
    if (state == u"lost"_s)
        return {tr("Pick another edge"), tr("Remove")};
    if (state == u"likely"_s)
        return {tr("Pick another edge"), tr("Remove"), tr("Keep it")};
    return {};
}

void DrawingMode::choose(int choice) {
    if (!m_page)
        return;
    if (const auto depth = depthToShow(); !depth.isEmpty()) {
        if (choice == 0) {
            m_sections->startThrough(depth);
        } else if (!m_page->send(u"hide_depth_hint"_s, {})) {
            m_problem = m_project.problem();
            announce();
        }
        return;
    }
    if (!m_page->paper().selectedTable().table.isEmpty())
        return chooseForTable(choice);
    if (!m_page->paper().chosenSymbol().isEmpty())
        return chooseForSymbol(choice);
    const auto dimension = m_page->paper().chosenDimension();
    if (dimension.isEmpty())
        return;
    const auto id = dimension[u"id"].toString();
    if (choice == 0) {
        m_tool->startRepair(dimension);
    } else if (choice == 1) {
        remove(id, {}, {});
    } else if (!m_page->send(u"repair_dimension"_s, {{u"dimension"_s, id}})) {
        m_problem = m_project.problem();
        announce();
    }
}

/** Takes the point 0,0 of the chosen table from a click, or gives it back the lower left corner of the view (R-DRW-008 C3). */
void DrawingMode::chooseForTable(int choice) {
    const auto table = m_page->paper().selectedTable().table;
    if (choice == 0) {
        m_holes->startOrigin(table);
    } else if (!m_page->send(u"set_hole_origin"_s, {{u"table"_s, table}})) {
        m_problem = m_project.problem();
        announce();
    }
}

/** Mends a frame that lost its face or a datum, or takes it away (R-DRW-011 C6). */
void DrawingMode::chooseForSymbol(int choice) {
    const auto symbol = m_page->paper().chosenSymbol();
    if (choice != 0)
        return removeSymbol(symbol);
    m_faces->startRepair(symbol, missingDatum(symbol));
}

/** Takes away a frame, the mark of a machined face or the letter of a datum. */
void DrawingMode::removeSymbol(const QJsonObject &symbol) {
    const auto id = symbol[u"id"].toString(), kind = symbol[u"kind"].toString();
    const bool removed = isFrame(symbol)        ? m_page->send(u"remove_geometric_tolerance"_s, {{u"tolerance"_s, id}})
                         : kind == u"finish"_s ? m_project.execute(commandText(u"unmark_machined"_s, {{u"marks"_s, QJsonArray{id}}}, newId()))
                                               : m_project.execute(commandText(u"remove_datum"_s, {{u"mark"_s, id}}, newId()));
    if (!removed) {
        m_problem = m_project.problem();
        announce();
    }
}

void DrawingMode::remove(const QString &dimension, const QString &view, const QString &table) {
    const bool removed = !table.isEmpty()       ? m_page->send(u"remove_hole_table"_s, {{u"table"_s, table}})
                         : dimension.isEmpty() ? m_page->send(u"remove_view"_s, {{u"view"_s, view}})
                                               : m_page->send(u"remove_dimension"_s, {{u"dimension"_s, dimension}});
    if (!removed) {
        m_problem = m_project.problem();
        announce();
    }
}

/** Goes to Model and opens the size that an imported dimension shows (I4): its rule in the sketch, or the fields of its step. */
void DrawingMode::openSource(const QString &) {
    const auto source = m_page->paper().chosenDimension()[u"sources"].toArray().first().toObject();
    const auto feature = source[u"feature"].toString();
    if (feature.isEmpty())
        return; // picked on the sheet: its value is the part's
    if (readSketch(m_project, feature)) {
        m_project.showPlace(feature, source[u"size"].toString());
        return;
    }
    m_host.showModel();
    if (auto *edit = m_host.modes.find<StepEdit>())
        edit->edit(feature);
}

bool DrawingMode::wantsEscape() const { return isOpen() && m_page && toolIsOn(); }

void DrawingMode::escape() {
    if (m_tool->isOn())
        m_tool->stepBack();
    else if (m_holes->isOn())
        m_holes->stop();
    else if (m_faces->isOn())
        m_faces->stepBack();
    else
        m_sections->stepBack();
}

QList<SearchEntry> DrawingMode::searchEntries() const { return m_bar->searchEntries(isOpen() && m_page && !m_page->sheet().isEmpty(), turned_parts::any(m_project)); }

bool DrawingMode::useEntry(const QString &entry) { return m_bar->use(entry); }

std::optional<QString> DrawingMode::name() const {
    if (!isOpen() || !m_page)
        return {};
    if (const auto dimension = m_page->paper().chosenDimension(); !dimension.isEmpty())
        return tr("Dimension · %1").arg(dimensionText(dimension));
    if (const auto table = m_page->paper().chosenTable(); !table.isEmpty())
        return tr("Hole table · %1").arg(viewTitle(table[u"view"].toString()));
    if (const auto symbol = m_page->paper().chosenSymbol(); !symbol.isEmpty())
        return symbolText(symbol);
    if (const auto kind = m_page->paper().selected(); !kind.isEmpty())
        return viewTitle(kind);
    const auto sheet = m_page->paper().sheet();
    return sheet.isEmpty() ? tr("Drawing") : sheet[u"name"].toString();
}

std::optional<QString> DrawingMode::properties() const {
    if (!isOpen() || !m_page)
        return {};
    if (const auto dimension = m_page->paper().chosenDimension(); !dimension.isEmpty()) {
        auto text = tr("The %1, in the %2").arg(dimensionKind(dimension), viewInWords(dimension[u"view"].toString()));
        if (!dimension[u"sources"].toArray().isEmpty())
            text += u"\n\n"_s + tr("A size of the model: change it there, and the drawing follows.");
        if (const auto message = dimensionMessage(dimension); !message.isEmpty())
            text += u"\n\n"_s + message;
        return text;
    }
    if (const auto table = m_page->paper().chosenTable(); !table.isEmpty()) {
        const auto row = rowOf(table, m_page->paper().selectedTable().hole);
        auto text = row.isEmpty() ? spokenTable(table) : spokenRow(row, m_project.units().id != u"mm"_s);
        if (const auto message = tableMessage(table); !message.isEmpty())
            text += u"\n\n"_s + message;
        return text;
    }
    if (const auto symbol = m_page->paper().chosenSymbol(); !symbol.isEmpty())
        return symbolMessage(symbol);
    if (!m_page->paper().selected().isEmpty() || m_faces->purpose() == FaceTool::Purpose::Finish || m_faces->face())
        return QString();
    if (const auto unplaced = m_import->unplaced(); !unplaced.isEmpty())
        return unplaced;
    return tr("Select something to see its settings"); // as in every workspace (R-TYPE-004 TC-1): a view, here
}

void DrawingMode::projectStarted() {
    m_problem.clear();
    if (m_page) {
        stopTools();
        m_import->clear();
        m_page->paper().clear();
    }
    showProperties();
}

void DrawingMode::workspaceLeft() {
    m_problem.clear();
    if (m_page) {
        stopTools();
        m_import->forgetMessage();
    }
}

/** The parts of the bodies selected in Model. */
QStringList DrawingMode::chosenParts() const {
    QStringList chosen;
    for (const auto &item : m_selection.items())
        for (const auto &part : m_project.parts())
            for (const auto &feature : part.features)
                if (feature.id == QString::fromStdString(item.body) && !chosen.contains(part.id))
                    chosen << part.id;
    return chosen;
}

void DrawingMode::showDimension(const QString &sheet, const QString &dimension) {
    if (!m_page)
        return;
    m_workspaces.go(WorkspaceSwitch::Drawing);
    m_page->openSheet(sheet);
    const auto choose = [this, dimension] {
        for (const auto &symbol : m_page->paper().symbols())
            if (isFrame(symbol.toObject()) && symbol.toObject()[u"id"].toString() == dimension)
                return m_page->paper().selectSymbol(SheetPaper::symbolKey(symbol.toObject()));
        m_page->paper().selectDimension(dimension);
    };
    if (m_page->isReading() || m_page->paper().sheet()[u"id"].toString() != sheet)
        connect(m_page, &DrawingPage::sheetRead, this, choose, Qt::SingleShotConnection);
    else
        choose();
}

void DrawingMode::newSheet() {
    if (!m_page)
        return;
    if (!isOpen())
        m_workspaces.go(WorkspaceSwitch::Drawing); // where the sheet will be, also when a PDF was wanted in Model
    auto *dialog = new NewSheetDialog(m_project, chosenParts(), m_page->window());
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &QDialog::accepted, this, [this, dialog] {
        if (m_page)
            m_page->openSheet(dialog->created());
    });
    dialog->open();
}

/** Whether the type of the project, or a tool set that was added to it, has the plans. */
bool DrawingMode::hasPlans() const {
    const auto has = [](const auto *offers) {
        return offers && std::ranges::any_of(offers->tools, [](const ProjectTypes::Named &tool) { return tool.id == u"print_plans"_s; });
    };
    const auto &types = m_host.types;
    return has(types.type(m_project.usedType(types.profiles()))) ||
           std::ranges::any_of(m_project.toolSets(), [&](const QString &set) { return has(types.toolSet(set)); });
}

// trace: R-WOOD-019.C7
void DrawingMode::openPlans(const QString &sheet) {
    if (!m_page)
        return;
    stopTools();
    auto *dialog = new PlanSetDialog(m_project, m_host.settings, m_askPlansFile, m_page->window());
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->want(sheet);
    connect(dialog, &PlanSetDialog::testFitWanted, this, [this] {
        m_workspaces.go(WorkspaceSwitch::Model);
        m_host.tools.start(u"exploded_view"_s);
    }, Qt::QueuedConnection); // when the dialog is gone
    dialog->open();
}

void DrawingMode::openTemplate() {
    if (!m_page)
        return;
    m_problem.clear();
    stopTools();
    const auto turned = turned_parts::bodies(m_project);
    QString body = turned.size() == 1 ? turned.first() : QString();
    for (const auto &item : m_selection.items())
        if (const auto id = QString::fromStdString(item.body); turned.contains(id))
            body = id;
    if (body.isEmpty()) {
        m_problem = turned.isEmpty() ? tr("There is no turned part yet: draw one with Turning profile in Model")
                                     : tr("Select the turned part in Model, then choose Turning template again");
        m_workspaces.go(WorkspaceSwitch::Drawing); // where it is said
        return announce();
    }
    announce();
    TurningTemplateDialog(m_project, m_host.settings, body, m_templateWork, m_page->window()).exec();
}
