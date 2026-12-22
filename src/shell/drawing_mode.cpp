#include "drawing_mode.h"

#include "drawing_page.h"
#include "interface_scale.h"
#include "new_sheet_dialog.h"
#include "project.h"
#include "screen_part.h"
#include "selection.h"
#include "sheet_paper.h"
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

DrawingMode::DrawingMode(const ModeHost &host) : m_project(host.project), m_selection(host.selection), m_workspaces(host.workspaces) {
    setParent(&host.owner);
    m_page = new DrawingPage(host.project, host.viewport, host.viewport.drawsIntoWindow());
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
    connect(m_page, &DrawingPage::shownChanged, this, [this] {
        showProperties();
        announce();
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

std::optional<QString> DrawingMode::hint() const {
    if (!isOpen() || !m_page)
        return {};
    if (m_page->sheetCount() == 0)
        return tr("No drawings yet · Click New sheet to draw a part");
    if (!m_page->paper().selected().isEmpty())
        return tr("Drag the view: it stays in line with the view it comes from · Hold Alt to move it freely");
    return tr("Click a view to set it, drag it to move it · Click a cell of the title block to type in it");
}

std::optional<QString> DrawingMode::name() const {
    if (!isOpen() || !m_page)
        return {};
    if (const auto kind = m_page->paper().selected(); !kind.isEmpty())
        return tr("%1 view").arg(viewName(kind));
    const auto sheet = m_page->paper().sheet();
    return sheet.isEmpty() ? tr("Drawing") : sheet[u"name"].toString();
}

std::optional<QString> DrawingMode::properties() const {
    if (!isOpen() || !m_page)
        return {};
    if (!m_page->paper().selected().isEmpty())
        return QString();
    return tr("Select something to see its settings"); // as in every workspace (R-TYPE-004 TC-1): a view, here
}

void DrawingMode::projectStarted() {
    if (m_page)
        m_page->paper().clear();
    showProperties();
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
