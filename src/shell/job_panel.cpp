#include "job_panel.h"

#include "cards.h"
#include "focus_tip.h"
#include "interface_scale.h"
#include "length_field.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "stock_facts.h"
#include "theme.h"
#include "translations.h"
#include "workholding_field.h"
#include "zero_field.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QCompleter>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScopedValueRollback>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>
#include <iterator>
#include <tuple>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

/** Chooses the entry with this ID; false when there is none. */
bool choose(QComboBox &list, const QString &id) {
    const int row = list.findData(id);
    if (row >= 0)
        list.setCurrentIndex(row);
    return row >= 0;
}

void fill(QComboBox &list, const QJsonArray &bodies, const QString &without = {}) {
    for (const auto &body : bodies)
        if (const auto id = body["id"_L1].toString(); id != without)
            list.addItem(body["name"_L1].toString(), id);
}

/** A row as wide as the form, below its name: the words of the choices are long, and the scroll bar takes room. */
void addBelowItsName(QFormLayout &form, const QString &label, QWidget *field, QLatin1StringView clause) {
    auto *name = new QLabel(label);
    name->setBuddy(field);
    form.addRow(name);
    auto *row = rowOf(field);
    nameScreenPart(*row, clause, label);
    form.addRow(row);
}

} // namespace

JobPanel::JobPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_heading(headingOf(tr("Job setup"))), m_ready(new QLabel), m_size(new QLabel), m_problem(new QLabel),
      m_name(new QLineEdit), m_bodies(new QComboBox), m_machine(new QComboBox), m_items(new QComboBox), m_blankBody(new QComboBox),
      m_kinds(new QButtonGroup(this)), m_machineSetup(new QPushButton), m_margin(new LengthField(project)), m_alongX(new LengthField(project)), m_alongY(new LengthField(project)),
      m_zero(new ZeroField), m_holding(new WorkholdingField(project)) {
    auto *layout = panelLayout(*this);
    layout->addWidget(m_heading);
    auto *fields = new QWidget;
    m_form = formOf(*fields);

    m_name->setObjectName(u"jobName"_s);
    m_name->setPlaceholderText(tr("Job"));
    m_name->setAccessibleName(tr("Name of the job"));
    addNamedRow(*m_form, tr("Name"), m_name, rowOf(m_name), "DLG-CAM-01.E9"_L1);
    m_bodies->setObjectName(u"jobBody"_s);
    showsWordsFrom(*m_bodies, WordsFrom::data);
    mayBeNarrow(*m_bodies);
    m_form->addRow(tr("Part to cut"), m_bodies);
    m_machine->setObjectName(u"jobMachine"_s);
    showsWordsFrom(*m_machine, WordsFrom::data);
    mayBeNarrow(*m_machine);
    auto *machineName = new QLabel(tr("Machine"));
    machineName->setBuddy(m_machine);
    auto *machineRow = rowOf(m_machine);
    nameScreenPart(*machineRow, "DLG-CAM-01.E1"_L1, tr("Machine"));
    m_form->addRow(machineName); // above the list, whose entries say whether the machine is ready
    m_form->addRow(machineRow);
    m_ready->setObjectName(u"jobMachineNote"_s);
    m_ready->setWordWrap(true);
    m_form->addRow(m_ready);
    m_machineSetup->setObjectName(u"jobMachineSetup"_s);
    m_machineSetup->setAutoDefault(false);
    connect(m_machineSetup, &QPushButton::clicked, this, [this] { emit machineSetupWanted(m_shownMachine); });
    m_form->addRow(rowOf(new QWidget, m_machineSetup));
    addBlankRows(*m_form);
    m_size->setWordWrap(true);
    m_size->setObjectName(u"DLG-CAM-01.E3"_s);
    m_size->setAccessibleName(tr("Size of the blank and travel of the machine"));
    m_form->addRow(m_size);
    addBelowItsName(*m_form, tr("Workholding"), m_holding, "DLG-CAM-01.E6"_L1);
    nameScreenPart(m_holding->check(), "DLG-CAM-01.E7"_L1, tr("Grip check"));
    m_form->addRow(&m_holding->check());
    addNamedRow(*m_form, tr("Zero"), m_zero, rowOf(m_zero), "DLG-CAM-01.E4"_L1);
    m_problem->setObjectName(u"jobProblem"_s);
    m_problem->setWordWrap(true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    addScrolled(*layout, fields);
    auto *foot = addFoot(*layout);
    foot->addRow(m_problem);

    const auto buttons = addOkCancel(*layout, "job"_L1);
    nameScreenPart(*buttons.row, "DLG-CAM-01.E8"_L1, tr("Create job and Cancel"));
    m_ok = buttons.ok;
    connect(buttons.ok, &QPushButton::clicked, this, [this] {
        for (auto *field : {m_margin, m_alongX, m_alongY})
            field->read(); // what is typed counts, though the field still has the keys
        emit accepted();
    });
    connect(buttons.cancel, &QPushButton::clicked, this, &JobPanel::cancelled);
    attachStatus(*this, *foot, *m_problem, nullptr, *buttons.ok);

    connect(m_machine, &QComboBox::activated, this, [this] {
        // trace: DLG-CAM-04.I1
        if (m_machine->currentData().toString().isEmpty()) { // New machine, which is none yet
            if (!choose(*m_machine, m_shownMachine))
                m_machine->setCurrentIndex(-1);
            emit machineSetupWanted({});
            return;
        }
        showMachine();
        change();
    });
    connect(m_bodies, &QComboBox::activated, this, [this] {
        m_body = m_bodies->currentData().toString();
        m_hasPiece = false; // that of the other part
        change();
    });
    connect(m_blankBody, &QComboBox::activated, this, &JobPanel::change);
    connect(m_items, &QComboBox::activated, this, [this](int row) {
        if (row >= 0 && row < m_stocks.size())
            m_item = m_stocks[row].stock;
        change();
    });
    connect(m_kinds, &QButtonGroup::idClicked, this, [this] {
        showBlankRows();
        change();
    });
    connect(m_margin, &LengthField::lengthChanged, this, [this] {
        m_hasMargin = true;
        change();
    });
    for (auto *side : {m_alongX, m_alongY})
        connect(side, &LengthField::lengthChanged, this, [this] {
            m_hasPiece = true;
            change();
        });
    connect(m_zero, &ZeroField::changed, this, &JobPanel::change);
    connect(m_holding, &WorkholdingField::changed, this, &JobPanel::change);
    connect(m_zero, &ZeroField::pickingChanged, this, &JobPanel::pickingChanged);
    begin();
}

/** The three ways to a blank under each other, each with its fields below it while it is chosen. */
void JobPanel::addBlankRows(QFormLayout &form) {
    auto *ways = new QWidget;
    auto *column = new QVBoxLayout(ways);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 2);
    for (const auto &[kind, text, name] : {std::tuple{Margin, tr("Part + margin"), "blankMargin"_L1}, std::tuple{Item, tr("From the stock library"), "blankItem"_L1},
                                           std::tuple{Body, tr("Body"), "blankBody"_L1}}) {
        auto *button = new QRadioButton(text);
        button->setObjectName(name);
        m_kinds->addButton(button, kind);
        column->addWidget(button);
    }
    m_kinds->button(Margin)->setToolTip(tr("A block around the part, larger on every side."));
    m_kinds->button(Item)->setToolTip(tr("A piece of a sheet, a board, a flat bar or a plate."));
    m_kinds->button(Body)->setToolTip(tr("Another body of the project, such as a casting."));
    ways->setFocusProxy(m_kinds->button(Margin));
    addBelowItsName(form, tr("Stock"), ways, "DLG-CAM-01.E2"_L1);

    // trace: R-CAM-003.C5
    const auto explained = tr("Extra material around the part. It holds the tabs and the pins.");
    m_margin->setObjectName(u"jobMargin"_s);
    m_margin->explain(explained);
    showsTipOnFocus(*m_margin);
    form.addRow(tr("Stock margin"), m_margin);

    m_items->setObjectName(u"jobItem"_s);
    m_items->setEditable(true); // to search among many
    m_items->setInsertPolicy(QComboBox::NoInsert);
    m_items->completer()->setFilterMode(Qt::MatchContains);
    m_items->completer()->setCompletionMode(QCompleter::PopupCompletion);
    m_items->lineEdit()->setPlaceholderText(tr("Type to search"));
    showsWordsFrom(*m_items, WordsFrom::data);
    mayBeNarrow(*m_items);
    form.addRow(tr("Material"), m_items);
    auto *piece = new QWidget;
    auto *row = new QHBoxLayout(piece);
    setScaledMargins(*row, 0);
    setScaledSpacing(*row, 4);
    m_alongX->setObjectName(u"jobPieceX"_s);
    m_alongX->setAccessibleName(tr("Length of the piece along X"));
    m_alongY->setObjectName(u"jobPieceY"_s);
    m_alongY->setAccessibleName(tr("Length of the piece along Y"));
    row->addWidget(m_alongX, 1);
    row->addWidget(new QLabel(u"×"_s));
    row->addWidget(m_alongY, 1);
    form.addRow(tr("Piece"), piece);
    m_blankBody->setObjectName(u"jobBlankBody"_s);
    showsWordsFrom(*m_blankBody, WordsFrom::data);
    mayBeNarrow(*m_blankBody);
    form.addRow(tr("Blank"), m_blankBody);
}

void JobPanel::showBlankRows() {
    const int kind = m_kinds->checkedId();
    m_form->setRowVisible(m_margin, kind == Margin);
    m_form->setRowVisible(m_items, kind == Item);
    m_form->setRowVisible(m_alongX->parentWidget(), kind == Item);
    m_form->setRowVisible(m_blankBody, kind == Body);
}

void JobPanel::change() {
    if (!m_isFilling)
        emit edited();
}

void JobPanel::setMachines(const QList<CamMachine> &machines) {
    const auto before = m_machine->currentData().toString();
    m_machines = machines;
    const bool isWanted = !m_wantedMachine.isEmpty();
    m_machine->clear();
    for (const auto &machine : machines)
        m_machine->addItem(tr("%1 · %2").arg(machine.name, machine.isReady ? tr("Ready") : tr("Not ready: %1").arg(machine.shortly)), machine.id);
    if (!m_missingMachine.isEmpty())
        m_machine->addItem(tr("%1 · Missing").arg(m_missingName), m_missingMachine);
    m_machine->addItem(tr("New machine"));
    if (!m_wantedMachine.isEmpty() && choose(*m_machine, m_wantedMachine))
        m_wantedMachine.clear();
    else if (before.isEmpty() || !choose(*m_machine, before)) {
        const auto ready = std::ranges::find_if(machines, &CamMachine::isReady);
        m_machine->setCurrentIndex(machines.isEmpty() ? -1 : ready == machines.end() ? 0 : int(std::distance(machines.begin(), ready)));
    }
    showMachine();
    if (isWanted && m_wantedMachine.isEmpty())
        change();
}

void JobPanel::useMachine(const QString &machine) {
    m_wantedMachine = machine;
    setMachines(m_machines);
}

const CamMachine *JobPanel::machine() const {
    const auto found = std::ranges::find(m_machines, m_machine->currentData().toString(), &CamMachine::id);
    return found == m_machines.end() ? nullptr : &*found;
}

/** What the chosen machine cannot do yet, which is no reason against the job (S3). */
void JobPanel::showMachine() {
    const auto *chosen = machine();
    const bool isMissing = !chosen && !m_missingMachine.isEmpty();
    m_ready->setText(isMissing ? tr("This machine is not in your library. Choose another one.")
                     : chosen && !chosen->isReady ? tr("You can plan and simulate on this machine, but not post: %1.").arg(chosen->missing)
                                                  : QString());
    m_form->setRowVisible(m_ready, !m_ready->text().isEmpty());
    m_shownMachine = m_machine->currentData().toString();
    m_machineSetup->setVisible(chosen);
    m_machineSetup->setText(chosen && !chosen->isReady ? tr("Finish setup") : tr("Change setup"));
}

void JobPanel::setStocks(const QList<BlankStock> &stocks) {
    if (stocks == m_stocks)
        return;
    const auto before = m_items->currentData().toString();
    m_stocks = stocks;
    m_items->clear();
    for (const auto &stock : stocks)
        m_items->addItem(stock.name, stock.id);
    if (before.isEmpty() || !choose(*m_items, before))
        showItem();
}

/** Its entry in the list, or its own name when the libraries have no such stock. */
void JobPanel::showItem() {
    const auto same = std::ranges::find(m_stocks, m_item, &BlankStock::stock);
    m_items->setCurrentIndex(same == m_stocks.end() ? -1 : int(std::distance(m_stocks.begin(), same)));
    if (same == m_stocks.end())
        m_items->setEditText(m_item["name"_L1].toString());
}

void JobPanel::start(const QString &job, const QString &name) {
    m_job = job;
    m_missingMachine.clear();
    m_missingName.clear();
    m_item = {};
    m_hasMargin = m_hasPiece = false;
    m_name->setText(name);
    m_heading->setText(tr("Job setup"));
    m_ok->setText(job.isEmpty() ? tr("Create job") : tr("Save"));
    m_zero->setPicking(false);
    m_margin->clear();
    m_size->clear();
    refuse({});
    setAcceptable(false); // until the core has looked at it
}

void JobPanel::begin(const QString &name, const QString &body) {
    const QScopedValueRollback filling(m_isFilling, true);
    start({}, name);
    m_setup.clear();
    m_holding->setHolding({});
    m_body = body;
    m_machine->setCurrentIndex(-1);
    setMachines(m_machines);
    m_items->setCurrentIndex(-1);
    m_kinds->button(Margin)->setChecked(true);
    showBlankRows();
    m_zero->setZero({});
    m_opened = arguments();
}

void JobPanel::edit(const CamJob &job, const QString &setup) {
    const QScopedValueRollback filling(m_isFilling, true);
    start(job.id, job.name);
    m_body = job.body;
    if (!job.setups.isEmpty()) {
        const auto chosen = std::ranges::find(job.setups, setup, &CamSetup::id);
        const auto &shown = chosen == job.setups.end() ? job.setups.first() : *chosen;
        m_setup = shown.id;
        m_holding->setHolding(shown.workholding);
        if (job.setups.size() > 1)
            m_heading->setText(tr("Job setup · Setup %1").arg(shown.name));
    }
    if (std::ranges::find(m_machines, job.machine, &CamMachine::id) == m_machines.end()) {
        m_missingMachine = job.machine;
        m_missingName = job.machineName;
    }
    setMachines(m_machines);
    choose(*m_machine, job.machine);
    showMachine();
    setBlank(job.blank);
    m_zero->setZero(job.zero);
    m_opened = arguments();
}

void JobPanel::setBlank(const QJsonObject &blank) {
    const QScopedValueRollback filling(m_isFilling, true);
    const auto kind = blank["kind"_L1].toString();
    if (kind == "margin"_L1) {
        m_margin->setLength(blank["margin"_L1].toDouble());
        m_hasMargin = true;
    } else if (kind == "item"_L1) {
        m_item = blank["item"_L1].toObject();
        m_alongX->setLength(blank["alongX"_L1].toDouble());
        m_alongY->setLength(blank["alongY"_L1].toDouble());
        m_hasPiece = true;
        showItem();
    } else if (kind == "body"_L1 && !choose(*m_blankBody, blank["body"_L1].toString())) {
        m_blankBody->addItem(QString(), blank["body"_L1].toString()); // its name comes with the plan
        m_blankBody->setCurrentIndex(m_blankBody->count() - 1);
    }
    m_kinds->button(kind == "item"_L1 ? Item : kind == "body"_L1 ? Body : Margin)->setChecked(true);
    showBlankRows();
}

/** Empty while something of it is not known yet. */
QJsonObject JobPanel::blank() const {
    switch (m_kinds->checkedId()) {
    case Item:
        if (m_item.isEmpty() || !m_hasPiece)
            return {};
        return {{u"kind"_s, u"item"_s}, {u"item"_s, m_item}, {u"alongX"_s, m_alongX->length()}, {u"alongY"_s, m_alongY->length()}};
    case Body:
        if (m_blankBody->currentIndex() < 0)
            return {};
        return {{u"kind"_s, u"body"_s}, {u"body"_s, m_blankBody->currentData().toString()}};
    default:
        return m_hasMargin ? QJsonObject{{u"kind"_s, u"margin"_s}, {u"margin"_s, m_margin->length()}} : QJsonObject{};
    }
}

QJsonObject JobPanel::question() const {
    QJsonObject question{{u"zero"_s, m_zero->zero()}, {u"workholding"_s, m_holding->holding()}};
    if (const auto *chosen = machine())
        question[u"machine"_s] = chosen->read;
    if (!m_body.isEmpty())
        question[u"body"_s] = m_body;
    if (const auto wanted = blank(); !wanted.isEmpty())
        question[u"blank"_s] = wanted;
    if (!m_job.isEmpty())
        question[u"job"_s] = m_job;
    if (!m_setup.isEmpty())
        question[u"setup"_s] = m_setup;
    return question;
}

QJsonObject JobPanel::arguments() const {
    auto args = question();
    args.remove("machine"_L1);
    if (const auto *chosen = machine()) {
        args[u"machine"_s] = QJsonObject{{u"id"_s, chosen->id}, {u"name"_s, chosen->name}};
        const auto travel = chosen->read["travel"_L1];
        if (travel["x"_L1].isDouble() && travel["y"_L1].isDouble())
            args[u"travel"_s] = QJsonObject{{u"x"_s, travel["x"_L1]}, {u"y"_s, travel["y"_L1]}};
    }
    if (const auto name = m_name->text().trimmed(); !name.isEmpty())
        args[u"name"_s] = name;
    return args;
}

// trace: R-CAM-002.C5, C8
void JobPanel::showPlan(const QJsonObject &plan) {
    if (plan.isEmpty())
        return;
    const QScopedValueRollback filling(m_isFilling, true);
    const auto bodies = plan["bodies"_L1].toArray();
    m_body = plan["body"_L1].toString();
    m_bodies->clear();
    fill(*m_bodies, bodies);
    choose(*m_bodies, m_body);
    m_form->setRowVisible(m_bodies, bodies.size() > 1);
    const auto blankBody = m_blankBody->currentData().toString();
    m_blankBody->clear();
    fill(*m_blankBody, bodies, m_body);
    choose(*m_blankBody, blankBody);

    bool isAskedAgain = false;
    const double margin = plan["margin"_L1].toDouble();
    if (!m_hasMargin) {
        m_margin->setLength(margin);
        m_hasMargin = true;
    }
    if (const auto part = plan["part"_L1].toObject(); !m_hasPiece && !part.isEmpty()) {
        const auto side = [&part, extra = 2 * margin](QLatin1StringView axis) { return part["high"_L1][axis].toDouble() - part["low"_L1][axis].toDouble() + extra; };
        m_alongX->setLength(side("x"_L1));
        m_alongY->setLength(side("y"_L1));
        m_hasPiece = true;
        isAskedAgain = m_kinds->checkedId() == Item && !m_item.isEmpty(); // the answer was about a block with a margin
    }
    if (m_job.isEmpty() && !m_opened.contains("blank"_L1))
        m_opened = arguments();

    const auto size = plan["size"_L1].toString(), travel = plan["travel"_L1].toString();
    const auto fit = plan["fit"_L1].toString();
    auto problem = plan["problem"_L1].toString();
    if (blank().isEmpty())
        problem = m_kinds->checkedId() == Item ? tr("Choose the material of the blank") : m_blankBody->count() == 0 ? tr("There is no other body to cut from") : tr("Choose the body to cut from");
    const auto thickness = plan["thickness"_L1].toString();
    const bool isSized = !size.isEmpty() && !blank().isEmpty();
    m_size->setText(!isSized           ? QString()
                    : travel.isEmpty() ? tr("Blank %1, %2 thick\nTravel not known").arg(size, thickness)
                    : fit == "fits"_L1 ? tr("Blank %1, %2 thick ✓\nTravel %3").arg(size, thickness, travel)
                                       : tr("Blank %1, %2 thick\nTravel %3").arg(size, thickness, travel));
    m_form->setRowVisible(m_size, isSized);
    colourWords(*m_size, fit == "large"_L1 ? wrongColour(palette()) : fit == "fits"_L1 && !travel.isEmpty() ? rightColour(palette()) : palette().color(QPalette::WindowText));
    if (const auto low = plan["box"_L1]["low"_L1], high = plan["box"_L1]["high"_L1]; high.isObject())
        m_holding->setBlank(high["x"_L1].toDouble() - low["x"_L1].toDouble(), high["y"_L1].toDouble() - low["y"_L1].toDouble(), high["z"_L1].toDouble() - low["z"_L1].toDouble());
    m_holding->showGrip(CamGrip::from(plan["grip"_L1].toObject()));
    refuse(problem);
    setAcceptable(problem.isEmpty());
    if (isAskedAgain)
        QMetaObject::invokeMethod(this, &JobPanel::edited, Qt::QueuedConnection);
}

void JobPanel::setZero(const QJsonObject &zero) {
    m_zero->setZero(zero);
    m_zero->setPicking(false);
    emit edited();
}

bool JobPanel::isPicking() const { return m_zero->isPicking(); }

QString JobPanel::heldBody() const { return m_kinds->checkedId() == Body ? m_blankBody->currentData().toString() : m_body; }
