#include "pin_map_mode.h"

#include "cut_tables.h"
#include "pin_map_panel.h"
#include "pin_words.h"
#include "preset_row.h"
#include "project.h"
#include "project_files.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "status_block.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QFileDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QMessageBox>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QTableWidget>

#include <optional>

using namespace Qt::StringLiterals;

PinMapMode::PinMapMode(const ModeHost &host) : PinMapMode(host, new PinMapPanel(host.project)) {}

PinMapMode::PinMapMode(const ModeHost &host, PinMapPanel *panel)
    : CircuitTool(host, u"pin_map"_s, tr("Pin map"),
                  CutTables::make(u"pinTable"_s, tr("Pin map"), {tr("Pin"), tr("What it can do"), tr("Wired to"), tr("Name in code")}), panel->presets(), panel),
      m_panel(panel), m_ask([this](const QString &file) {
          return QFileDialog::getSaveFileName(m_host.viewport.window(), tr("Export as Arduino header"),
                                              ProjectFiles::folderOf(m_host.project, m_host.settings) + u'/' + file, tr("Arduino headers (*.h)"));
      }),
      m_reader(host.project, u"pin_map"_s, [this](const QJsonObject &map) { take(map); }) {
    nameScreenPart(table(), "SCR-ELEC-07.E1"_L1, tr("Pin map"));
    table().setSelectionMode(QAbstractItemView::SingleSelection);
    table().installEventFilter(this);
    connect(&table(), &QTableWidget::itemSelectionChanged, this, &PinMapMode::showRow);
    connect(&table(), &QTableWidget::cellDoubleClicked, panel, &PinMapPanel::editPin);
    connect(panel, &PinMapPanel::controllerChosen, this, [this](const QString &controller) {
        m_controller = controller;
        m_chosen.clear();
        read();
    });
    connect(panel, &PinMapPanel::wiredTo, this, &PinMapMode::wire);
    connect(panel, &PinMapPanel::named, this, [this](const QString &name) {
        m_panel->tellProblem(execute(u"name_pin"_s, {{u"pin"_s, m_chosen}, {u"name"_s, name}}) ? QString() : problem());
    });
    connect(panel, &PinMapPanel::partChosen, this, &PinMapMode::read);
    connect(panel, &PinMapPanel::connectWanted, this, &PinMapMode::connectPart);
    connect(panel, &PinMapPanel::exportWanted, this, &PinMapMode::saveHeader);
    start();
}

std::optional<QString> PinMapMode::hint() const {
    if (!isShown())
        return {};
    if (m_map[u"controller"].toString().isEmpty())
        return tr("Place a controller first, for example an ESP32 DevKit.");
    return tr("Choose a pin in the table, then what it is wired to, or choose a preset.");
}

void PinMapMode::projectStarted() {
    CircuitTool::projectStarted();
    m_controller.clear();
    m_chosen.clear();
}

void PinMapMode::read() { m_reader.read({{u"controller"_s, m_controller}, {u"pin"_s, m_panel->part()}}); }

void PinMapMode::turned(bool isOpen) {
    m_panel->tellProblem({});
    if (!isOpen) {
        m_reader.cancel();
        m_map = {};
    }
}

// trace: SCR-ELEC-07.E1, S2, S5
void PinMapMode::take(const QJsonObject &map) {
    if (map.isEmpty() || !isShown())
        return;
    const bool isOther = map[u"controller"] != m_map[u"controller"];
    m_map = map;
    m_controller = map[u"controller"].toString();
    presets().read(m_controller);
    m_panel->showMap(map);
    {
        const QSignalBlocker quiet(table());
        table().setRowCount(0);
        const auto rows = map[u"rows"].toArray();
        for (const auto &row : rows) {
            const auto wrong = row[u"problem"].toString();
            const bool clashes = row[u"clash"].toBool();
            auto tip = row[u"note"].toString();
            if (!wrong.isEmpty())
                tip = wrong;
            else if (clashes)
                tip = map[u"header_problem"].toString();
            const int number = CutTables::addRow(
                table(), {row[u"label"].toString(), pin_words::abilitiesText(row[u"can"].toArray()), row[u"wired"].toString(), row[u"name"].toString()}, tip);
            if (!wrong.isEmpty() || clashes)
                for (int column = 0; column < table().columnCount(); ++column)
                    table().item(number, column)->setForeground(wrongColour(table().palette()));
            if (row[u"pin"].toString() == m_chosen)
                table().selectRow(number);
        }
    }
    m_panel->showPin(chosen());
    m_panel->showFile(header()[u"file"].toString());
    if (isOther)
        announce();
}

QJsonObject PinMapMode::chosen() const {
    const auto rows = table().selectionModel()->selectedRows();
    return rows.isEmpty() ? QJsonObject() : m_map[u"rows"][rows.first().row()].toObject();
}

void PinMapMode::showRow() {
    const auto row = chosen();
    m_chosen = row[u"pin"].toString();
    m_panel->tellProblem({});
    m_panel->showPin(row);
}

/** What the pin had goes off it first, in the same step; parts on one I²C bus share their pins, and stay. */
// trace: SCR-ELEC-07.I2, I3
void PinMapMode::wire(const QString &part) {
    const auto group = newId();
    const auto pin = m_chosen;
    bool isDone = true, isChanged = false;
    const auto parts = m_map[u"parts"].toArray();
    const auto isBus = [](const QJsonValue &one) { return one[u"ability"].toString() == "sda"_L1 || one[u"ability"].toString() == "scl"_L1; };
    bool joinsBus = false;
    for (const auto &one : parts)
        joinsBus = joinsBus || (one[u"pin"].toString() == part && isBus(one));
    for (const auto &one : parts) {
        const auto id = one[u"pin"].toString();
        if (!isDone || one[u"on"].toString() != pin || id == part || (joinsBus && isBus(one)))
            continue;
        isDone = execute(u"assign_pin"_s, {{u"pin"_s, id}, {u"to"_s, QJsonValue()}}, group);
        isChanged = isChanged || isDone;
    }
    if (isDone && !part.isEmpty())
        isDone = execute(u"assign_pin"_s, {{u"pin"_s, part}, {u"to"_s, pin}}, group);
    const auto why = isDone ? QString() : problem();
    if (!isDone && isChanged)
        m_host.project.undo();
    m_panel->tellProblem(why);
    if (!isDone)
        m_panel->showPin(chosen());
}

// trace: R-ELEC-032.C2, C6, SCR-ELEC-07.S4
void PinMapMode::connectPart(const QString &pin) {
    const auto part = m_panel->part();
    m_panel->tellProblem(execute(u"assign_pin"_s, {{u"pin"_s, part}, {u"to"_s, pin.isEmpty() ? m_controller : pin}}) ? QString() : problem());
}

QJsonObject PinMapMode::header() const {
    const auto text = m_host.project.query(u"pin_header"_s, QJsonDocument(QJsonObject{{u"controller"_s, m_controller}}).toJson(QJsonDocument::Compact));
    return text ? QJsonDocument::fromJson(*text).object() : QJsonObject();
}

// trace: R-ELEC-033.C5, SCR-ELEC-07.E5
void PinMapMode::saveHeader() {
    const auto made = header();
    if (const auto why = made[u"problem"].toString(); !why.isEmpty()) {
        m_panel->tellProblem(why);
        return;
    }
    const auto path = m_ask(made[u"file"].toString());
    if (path.isEmpty())
        return;
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly) && file.write(made[u"text"].toString().toUtf8()) >= 0 && file.commit())
        return;
    auto *box = new QMessageBox(QMessageBox::Warning, tr("Export as Arduino header"), tr("The header could not be saved."), QMessageBox::Ok, m_host.viewport.window());
    box->setInformativeText(file.errorString());
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
}

/** Enter in the table goes to what the pin is wired to. */
// trace: SCR-ELEC-07.A1
bool PinMapMode::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            m_panel->editPin();
            return true;
        }
    }
    return CircuitTool::eventFilter(watched, event);
}
