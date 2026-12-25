#include "drawing_mode.h"

#include "dimension_tool.h"
#include "drawing_bar.h"
#include "drawing_page.h"
#include "interface_scale.h"
#include "new_sheet_dialog.h"
#include "project.h"
#include "screen_part.h"
#include "selection.h"
#include "sheet_dimensions.h"
#include "sheet_import.h"
#include "sheet_paper.h"
#include "sketch_canvas.h"
#include "step_edit.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QJsonArray>
#include <QJsonValue>
#include <QLabel>

#include <cmath>
#include <optional>

using Qt::StringLiterals::operator""_s;

DrawingMode::DrawingMode(const ModeHost &host) : m_host(host), m_project(host.project), m_selection(host.selection), m_workspaces(host.workspaces) {
    setParent(&host.owner);
    m_page = new DrawingPage(host.project, host.viewport, host.viewport.drawsIntoWindow());
    m_tool = new DimensionTool(host.project, *m_page);
    m_import = new SheetImport(host.project, *m_page);
    m_bar = new DrawingBar;
    host.addBar(m_bar);
    m_properties = makeProperties();
    m_properties->hide();
    host.properties.insertWidget(host.properties.count() - 1, m_properties); // above the free space
    connect(&host.workspaces, &WorkspaceSwitch::shown, this, [this](WorkspaceSwitch::Workspace workspace) {
        if (m_page)
            m_page->showPage(workspace == WorkspaceSwitch::Drawing);
        showProperties();
        announce();
    });
    connect(m_page, &DrawingPage::newSheetWanted, this, &DrawingMode::newSheet);
    connect(m_bar, &DrawingBar::dimensionWanted, this, &DrawingMode::useDimension);
    connect(m_bar, &DrawingBar::importWanted, m_import, [this] {
        m_problem.clear();
        m_tool->stop();
        m_import->start();
    });
    connect(&m_page->paper(), &SheetPaper::removeWanted, this, &DrawingMode::remove);
    connect(&m_page->paper(), &SheetPaper::openWanted, this, &DrawingMode::openSource);
    const auto show = [this] {
        showTools();
        showProperties();
        announce();
    };
    connect(m_tool, &DimensionTool::changed, this, show);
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
    m_hidden->setChecked(view[u"hidden"].toBool());
    m_smooth->setChecked(view[u"smooth"].toBool());
    m_refs->setChecked(view[u"refs"].toBool());
}

bool DrawingMode::isOpen() const { return m_workspaces.workspace() == WorkspaceSwitch::Drawing; }

QWidget *DrawingMode::overView() const { return m_page; }

QWidget *DrawingMode::bar() const { return m_bar; }

void DrawingMode::showTools() {
    if (m_page)
        m_bar->showTools(!m_page->sheet().isEmpty(), m_tool->isOn(), m_import->isRunning());
}

void DrawingMode::useDimension() {
    m_problem.clear();
    m_import->forgetMessage();
    if (m_tool->isOn())
        m_tool->stop();
    else
        m_tool->start();
    showTools(); // the button, also when nothing began
}

std::optional<QString> DrawingMode::hint() const {
    if (!isOpen() || !m_page)
        return {};
    if (m_page->sheetCount() == 0)
        return tr("No drawings yet · Click New sheet to draw a part");
    if (m_tool->isOn())
        return m_tool->hint();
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
    if (!m_page->paper().selected().isEmpty())
        return tr("Drag the view: it stays in line with the view it comes from · Hold Alt to move it freely");
    return tr("Click a view to set it, drag it to move it · Click a cell of the title block to type in it");
}

bool DrawingMode::hintIsNeeded() const {
    return isOpen() && m_page && (m_tool->isOn() || !m_problem.isEmpty() || !m_import->message().isEmpty() || !choices().isEmpty());
}

/** For a dimension that lost its edge, or may have (S3): another edge, away with it, or it is still the one. */
QStringList DrawingMode::choices() const {
    if (!isOpen() || !m_page || m_tool->isOn() || !m_problem.isEmpty() || !m_import->message().isEmpty() || m_import->isRunning())
        return {};
    const auto state = m_page->paper().chosenDimension()[u"state"].toString();
    if (state == u"lost"_s)
        return {tr("Pick another edge"), tr("Remove")};
    if (state == u"likely"_s)
        return {tr("Pick another edge"), tr("Remove"), tr("Keep it")};
    return {};
}

void DrawingMode::choose(int choice) {
    const auto dimension = m_page ? m_page->paper().chosenDimension() : QJsonObject();
    if (dimension.isEmpty())
        return;
    const auto id = dimension[u"id"].toString();
    if (choice == 0) {
        m_tool->startRepair(dimension);
    } else if (choice == 1) {
        remove(id, {});
    } else if (!m_page->send(u"repair_dimension"_s, {{u"dimension"_s, id}})) {
        m_problem = m_project.problem();
        announce();
    }
}

void DrawingMode::remove(const QString &dimension, const QString &view) {
    const bool removed = dimension.isEmpty() ? m_page->send(u"remove_view"_s, {{u"view"_s, view}})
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

bool DrawingMode::wantsEscape() const { return isOpen() && m_tool && m_tool->isOn(); }

void DrawingMode::escape() { m_tool->stepBack(); }

QList<SearchEntry> DrawingMode::searchEntries() const { return m_bar->searchEntries(isOpen() && m_page && !m_page->sheet().isEmpty()); }

bool DrawingMode::useEntry(const QString &entry) { return m_bar->use(entry); }

std::optional<QString> DrawingMode::name() const {
    if (!isOpen() || !m_page)
        return {};
    if (const auto dimension = m_page->paper().chosenDimension(); !dimension.isEmpty())
        return tr("Dimension · %1").arg(dimension[u"text"].toString());
    if (const auto kind = m_page->paper().selected(); !kind.isEmpty())
        return tr("%1 view").arg(viewName(kind));
    const auto sheet = m_page->paper().sheet();
    return sheet.isEmpty() ? tr("Drawing") : sheet[u"name"].toString();
}

std::optional<QString> DrawingMode::properties() const {
    if (!isOpen() || !m_page)
        return {};
    if (const auto dimension = m_page->paper().chosenDimension(); !dimension.isEmpty()) {
        auto text = tr("The %1, in the %2 view").arg(dimensionKind(dimension), viewName(dimension[u"view"].toString()).toLower());
        if (!dimension[u"sources"].toArray().isEmpty())
            text += u"\n\n"_s + tr("A size of the model: change it there, and the drawing follows.");
        if (const auto message = dimensionMessage(dimension); !message.isEmpty())
            text += u"\n\n"_s + message;
        return text;
    }
    if (!m_page->paper().selected().isEmpty())
        return QString();
    if (const auto unplaced = m_import->unplaced(); !unplaced.isEmpty())
        return unplaced;
    return tr("Select something to see its settings"); // as in every workspace (R-TYPE-004 TC-1): a view, here
}

void DrawingMode::projectStarted() {
    m_problem.clear();
    if (m_page) {
        m_tool->stop();
        m_import->clear();
        m_page->paper().clear();
    }
    showProperties();
}

void DrawingMode::workspaceLeft() {
    m_problem.clear();
    if (m_page) {
        m_tool->stop();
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

void DrawingMode::newSheet() {
    if (!m_page)
        return;
    auto *dialog = new NewSheetDialog(m_project, chosenParts(), m_page->window());
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &QDialog::accepted, this, [this, dialog] {
        if (m_page)
            m_page->openSheet(dialog->created());
    });
    dialog->open();
}
