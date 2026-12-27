#include "cabinet_facts.h"

#include "interface_scale.h"
#include "library_rail.h"
#include "model_tree.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "scene.h"
#include "selection.h"
#include "sketch_command.h"
#include "step_edit.h"
#include "stock_facts.h"
#include "theme.h"
#include "tool_register.h"
#include "translations.h"
#include "value_field.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QBoxLayout>
#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

CabinetSection::CabinetSection(Project &project)
    : m_project(project), m_name(headingOf({})), m_heading(headingOf({})), m_size(new QLabel), m_problem(new QLabel), m_list(new QVBoxLayout),
      m_drawers(new QPushButton), m_panel(new QWidget), m_form(formOf(*m_panel)), m_sheet(new QComboBox), m_offset(new ValueField(project, u"length"_s)) {
    setObjectName(u"DLG-WOOD-01.E3"_s);
    auto *layout = panelLayout(*this);
    showsWordsFrom(*m_name, WordsFrom::data);
    layout->addWidget(m_name);
    auto *list = new QWidget;
    list->setAccessibleName(tr("Panels of the cabinet"));
    list->setLayout(m_list);
    m_list->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_list, 2);
    layout->addWidget(list);

    showsWordsFrom(*m_heading, WordsFrom::data);
    m_form->addRow(m_heading);
    m_sheet->setAccessibleName(tr("Sheet of this panel"));
    m_sheet->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_sheet->setMinimumContentsLength(8);
    showsWordsFrom(*m_sheet, WordsFrom::data);
    connect(m_sheet, &QComboBox::activated, this, [this] { send({{u"stock"_s, m_sheet->currentData().toJsonObject()}}); });
    m_form->addRow(tr("Sheet"), m_sheet);
    auto *more = new QPushButton(tr("Other sheets"));
    more->setToolTip(tr("Opens the shelf Sheet goods. Use this stock there gives one to the selected panel"));
    connect(more, &QPushButton::clicked, this, &CabinetSection::sheetsWanted);
    m_form->addRow(more);
    m_offset->setLabel(tr("front edge"));
    m_offset->line()->setAccessibleName(tr("Front edge"));
    m_offset->setToolTip(tr("How far this panel comes forward from its place; a length below 0 sets it back"));
    connect(m_offset, &ValueField::formulaChanged, this, [this](const QString &formula) {
        QJsonObject args{{u"offset"_s, formula}};
        if (!m_offset->create().isEmpty())
            args.insert(u"create"_s, createArgument(m_offset->create()));
        send(args);
    });
    m_form->addRow(tr("Front edge"), m_offset);
    showsWordsFrom(*m_size, WordsFrom::data);
    m_size->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_form->addRow(tr("Finished"), m_size);
    m_problem->setObjectName(u"cabinetPanelProblem"_s);
    m_problem->setWordWrap(true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_form->addRow(m_problem);
    m_panel->hide();
    layout->addWidget(m_panel);
    connect(&project, &Project::rebuildMoved, this, &CabinetSection::sendNext, Qt::QueuedConnection);
    connect(&project, &Project::opened, this, [this] { m_waiting.clear(); });

    auto *sizes = new QPushButton(tr("Change size"));
    sizes->setToolTip(tr("Opens the outside size of the cabinet; panels and drawers follow it"));
    connect(sizes, &QPushButton::clicked, this, &CabinetSection::sizesWanted);
    connect(m_drawers, &QPushButton::clicked, this, &CabinetSection::drawersWanted);
    layout->addWidget(rowOf(sizes, m_drawers));
    whenScaled(*this, [this] { this->layout()->setContentsMargins(scaled(8), scaled(4), scaled(8), scaled(4)); });
}

void CabinetSection::addRow(const CabinetPart &part) {
    auto *row = new QWidget;
    row->setAccessibleName(part.name);
    row->installEventFilter(this);
    auto *line = new QHBoxLayout(row);
    line->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*line, 4);
    auto *name = new QLabel(part.name);
    showsWordsFrom(*name, WordsFrom::data);
    line->addWidget(name, 1);
    const auto addButton = [&](const QString &words, const QString &spoken, auto pressed) {
        auto *button = new QPushButton(words);
        button->setAccessibleName(spoken);
        button->installEventFilter(this);
        connect(button, &QPushButton::clicked, this, pressed);
        line->addWidget(button);
    };
    if (!part.joint.isEmpty())
        addButton(tr("Edit joint"), tr("Edit joint of %1").arg(part.name), [this, joint = part.joint] { emit jointWanted(joint); });
    addButton(tr("Edit panel"), tr("Edit panel %1").arg(part.name), [this, feature = part.feature] { emit panelWanted(feature); });
    m_list->addWidget(row);
    m_rows.append({part, row});
}

void CabinetSection::showCabinet(const Cabinet &cabinet, const CabinetPart *drawerPart) {
    auto parts = cabinet.panels;
    if (drawerPart)
        parts << *drawerPart;
    QString shown;
    for (const auto &part : parts)
        shown += part.feature + u'\n' + part.name + u'\n' + part.joint + u'\n';
    if (shown != m_shown) {
        m_shown = shown;
        point({});
        for (const auto &one : std::as_const(m_rows)) {
            one.row->hide();
            one.row->deleteLater(); // it may be the one whose button was pressed
        }
        m_rows.clear();
        for (const auto &part : parts)
            addRow(part);
    } else {
        for (qsizetype i = 0; i < m_rows.size(); ++i)
            m_rows[i].part = parts[i];
    }
    m_name->setText(cabinet.name);
    m_drawers->setText(cabinet.drawers ? tr("Edit drawers") : tr("Add drawers"));
    if (!editedPart())
        m_edited.clear();
    fill();
}

const CabinetPart *CabinetSection::editedPart() const {
    const auto found = std::ranges::find_if(m_rows, [&](const auto &one) { return one.part.feature == m_edited; });
    return found == m_rows.end() ? nullptr : &found->part;
}

void CabinetSection::edit(const QString &feature) {
    m_edited = feature;
    fill();
    if (editedPart())
        m_sheet->setFocus(Qt::OtherFocusReason);
}

/** Shows the values of the panel that is open. */
void CabinetSection::fill() {
    const auto *part = editedPart();
    m_panel->setVisible(part != nullptr);
    if (!part)
        return;
    m_heading->setText(part->name);
    m_sheet->clear();
    for (const auto &stock : readStocks(m_project).all) {
        if (stock.form != "sheet"_L1)
            continue;
        m_sheet->addItem(stock.name, stock.stock);
        if (stock.id == part->stock)
            m_sheet->setCurrentIndex(m_sheet->count() - 1);
    }
    const bool isOfDrawer = !QStringList{u"top"_s, u"bottom"_s, u"left"_s, u"right"_s, u"back"_s}.contains(part->role);
    m_form->setRowVisible(m_offset, !isOfDrawer);
    m_offset->setOwner(part->feature, u"offset"_s);
    if (!m_offset->isEdited()) {
        const auto text = m_project.query(u"step_settings"_s, QJsonDocument(QJsonObject{{u"feature"_s, part->feature}}).toJson());
        const auto step = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
        const auto formula = settingText(m_project, step["settings"_L1].toObject(), step["formulas"_L1].toObject(), u"offset"_s);
        m_offset->setFormula(formula.isEmpty() ? lengthWords(m_project, 0) : formula);
    }
    m_size->setText(part->size);
    m_form->setRowVisible(m_size, !part->size.isEmpty());
    operation_panel::showProblem(*m_problem, *this, *m_form, part->problem);
}

/** The core takes no change of a panel while it rebuilds, as after the change before this one: what comes meanwhile waits. */
void CabinetSection::send(const QJsonObject &changes) {
    auto args = changes;
    args.insert(u"feature"_s, m_edited);
    m_waiting << args;
    sendNext();
}

void CabinetSection::sendNext() {
    if (m_waiting.isEmpty() || m_project.rebuild().isRunning)
        return;
    const auto args = m_waiting.takeFirst();
    if (m_project.execute(commandText(u"edit_panel"_s, args, newId())))
        return;
    if (args["feature"_L1] != m_edited)
        return;
    const auto why = m_project.problem();
    if (args.contains("offset"_L1)) {
        m_offset->refuse(why);
    } else {
        fill(); // the sheet that it still has
        operation_panel::showProblem(*m_problem, *this, *m_form, why);
    }
}

QWidget *CabinetSection::row(const QString &role) const {
    const auto found = std::ranges::find_if(m_rows, [&](const auto &one) { return one.part.role == role; });
    return found == m_rows.end() ? nullptr : found->row;
}

void CabinetSection::point(const QString &body) {
    if (body == m_pointed)
        return;
    m_pointed = body;
    emit pointedChanged();
}

bool CabinetSection::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (type == QEvent::Enter || type == QEvent::Leave || type == QEvent::FocusIn || type == QEvent::FocusOut)
        for (const auto &one : std::as_const(m_rows)) {
            // The pointer counts for the whole row, which it does not leave for a button in it; the focus is on a button.
            const bool isRow = watched == one.row, isInRow = !isRow && watched->parent() == one.row;
            if ((isRow && type == QEvent::Enter) || (isInRow && type == QEvent::FocusIn))
                point(one.part.body);
            else if (m_pointed == one.part.body && ((isRow && type == QEvent::Leave) || (isInRow && type == QEvent::FocusOut)))
                point({});
        }
    return QWidget::eventFilter(watched, event);
}

CabinetFacts::CabinetFacts(const ModeHost &host)
    : m_project(host.project), m_selection(host.selection), m_tools(host.tools), m_viewport(host.viewport), m_tree(host.tree),
      m_section(new CabinetSection(host.project)) {
    setParent(&host.owner);
    m_section->hide();
    int row = 0; // under the stock of the body (StockCutFacts)
    while (row < host.properties.count() && !(host.properties.itemAt(row)->widget() && host.properties.itemAt(row)->widget()->objectName() == "stockOfBody"_L1))
        ++row;
    host.properties.insertWidget(std::min(row + 1, host.properties.count()), m_section);
    m_viewport.addLayer(*this, Rank::ModelTool);
    m_viewport.keep(*this);
    for (const auto changed : {&Project::changed, &Project::opened, &Project::unitsChanged})
        connect(&m_project, changed, this, &CabinetFacts::show);
    connect(&m_project, &Project::bodiesChanged, this, &CabinetFacts::show); // the finished sizes
    connect(&m_selection, &Selection::changed, this, &CabinetFacts::show);
    connect(&m_tree, &ModelTree::chosenChanged, this, &CabinetFacts::show);
    connect(&m_tools, &ToolRegister::activeChanged, this, &CabinetFacts::show);
    connect(m_section, &CabinetSection::pointedChanged, &m_viewport, qOverload<>(&Viewport::update));
    connect(m_section, &CabinetSection::sheetsWanted, this, [&library = host.library] { library.openShelf(u"sheet_goods"_s); });
    connect(m_section, &CabinetSection::panelWanted, this, &CabinetFacts::openPanel);
    if (auto *steps = host.modes.find<StepEdit>()) {
        steps->offer(u"panel"_s, [this](const QString &step) { return openPanel(step); });
        connect(m_section, &CabinetSection::jointWanted, steps, &StepEdit::edit);
        connect(m_section, &CabinetSection::sizesWanted, steps, [this, steps] { steps->edit(m_shown.feature); });
        connect(m_section, &CabinetSection::drawersWanted, steps, [this, steps] {
            if (m_shown.drawers)
                steps->edit(m_shown.drawers->feature);
            else
                m_tools.start(u"drawers"_s);
        });
    }
}

CabinetFacts::~CabinetFacts() { delete m_section; }

void CabinetFacts::show() {
    if (!m_section)
        return;
    const auto all = m_project.isClosed() || !m_tools.active().isEmpty() || !m_tools.held().isEmpty() ? QList<Cabinet>() : readCabinets(m_project);
    const auto &items = m_selection.items();
    auto body = items.empty() ? QString() : QString::fromStdString(items.front().body);
    if (std::ranges::any_of(items, [&](const auto &item) { return item.body != items.front().body; }))
        body.clear();
    const auto chosen = items.empty() ? m_tree.chosenPart() : QString();
    if (!chosen.isEmpty())
        for (const auto &part : m_project.parts())
            if (part.id == chosen && !part.features.isEmpty())
                body = part.features.first().id;
    const auto found = body.isEmpty() ? all.end() : std::ranges::find_if(all, [&](const auto &one) { return one.has(body); });
    if (found == all.end()) {
        m_shown = {};
        m_section->edit({});
        m_section->hide();
        m_viewport.update();
        return;
    }
    m_shown = *found;
    const CabinetPart *ofDrawer = nullptr;
    if (found->drawers)
        if (const auto part = std::ranges::find(found->drawers->parts, body, &CabinetPart::body); part != found->drawers->parts.end())
            ofDrawer = &*part;
    if (const auto *edited = found->part(m_section->edited()); edited && edited->body != body)
        m_section->edit({}); // another part was selected
    m_section->showCabinet(*found, ofDrawer);
    m_section->show();
    m_viewport.update();
}

/** Selects the body of a panel and opens its sizes under the list (I3); false when no cabinet has it. */
bool CabinetFacts::openPanel(const QString &feature) {
    for (const auto &cabinet : readCabinets(m_project))
        if (const auto *part = cabinet.part(feature)) {
            if (!m_tools.active().isEmpty())
                m_tools.endActive();
            m_selection.set({render::Item{.body = part->body.toStdString(), .kind = render::Kind::body, .number = 0}});
            show();
            m_section->edit(feature);
            return true;
        }
    return false;
}

void CabinetFacts::draw(render::View &view, const ViewColours &colours) {
    if (!m_section || m_section->pointed().isEmpty())
        return;
    const auto &tint = colours.accentFace;
    view.colours[m_section->pointed().toStdString()] = {tint.redF(), tint.greenF(), tint.blueF(), 1};
}
