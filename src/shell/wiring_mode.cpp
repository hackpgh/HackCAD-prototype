#include "wiring_mode.h"

#include "board_mode.h"
#include "cable_panel.h"
#include "cut_tables.h"
#include "length_field.h"
#include "pin_words.h"
#include "preset_row.h"
#include "project.h"
#include "screen_part.h"
#include "tool_register.h"
#include "viewport.h"
#include "wiring_panel.h"

#include <QAction>
#include <QClipboard>
#include <QEvent>
#include <QGuiApplication>
#include <QJsonArray>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QSignalBlocker>
#include <QTableWidget>

#include <optional>
#include <tuple>
#include <utility>

using namespace Qt::StringLiterals;

WiringMode::WiringMode(const ModeHost &host) : WiringMode(host, new WiringPanel(host.project, host.settings)) {}

WiringMode::WiringMode(const ModeHost &host, WiringPanel *panel)
    : CircuitTool(host, u"wiring"_s, tr("Wiring"), CutTables::make(u"wiringTable"_s, tr("Wiring list"), {tr("From"), tr("To"), tr("Net"), tr("Length"), tr("With spare")}),
                  panel->presets(), panel),
      m_wires(new LooseWires(host)), m_panel(panel) {
    nameScreenPart(table(), "SCR-ELEC-06.E1"_L1, tr("Wiring list"));
    nameScreenPart(below().total(), "SCR-ELEC-06.E5"_L1, {});
    table().setSelectionMode(QAbstractItemView::SingleSelection);
    table().setMouseTracking(true);
    table().viewport()->installEventFilter(this);
    table().installEventFilter(this);
    host.viewport.installEventFilter(this);
    auto *remove = new QAction(tr("Delete connection"), &table());
    remove->setShortcuts({QKeySequence::Delete, QKeySequence(Qt::Key_Backspace)});
    remove->setShortcutContext(Qt::WidgetShortcut);
    table().addAction(remove);
    table().setContextMenuPolicy(Qt::ActionsContextMenu);
    connect(remove, &QAction::triggered, this, &WiringMode::remove);
    connect(&table(), &QTableWidget::itemSelectionChanged, this, &WiringMode::showRow);
    connect(&table(), &QTableWidget::cellEntered, this, [this](int row) { m_wires->setLit(row); });
    connect(m_wires, &LooseWires::listRead, this, &WiringMode::show);
    connect(m_wires, &LooseWires::pinPicked, this, &WiringMode::pick);
    connect(panel, &WiringPanel::pasteWanted, this, &WiringMode::paste);
    connect(panel, &WiringPanel::connectWanted, this, &WiringMode::join);
    connect(panel, &WiringPanel::deleteWanted, this, &WiringMode::remove);
    connect(&panel->cable(), &CablePanel::wanted, this, [this](const QString &command, const QJsonObject &args) {
        std::tie(m_chosenFrom, m_chosenTo) = m_panel->cable().connection(); // a question that is answered leaves its cable chosen
        m_panel->tellProblem(execute(command, args) ? QString() : problem());
    });
    connect(&panel->cable(), &CablePanel::told, panel, &WiringPanel::tellProblem);
    const auto setLength = [this](const QJsonValue &length) {
        const auto row = chosen();
        const bool isDone = row.isEmpty() || execute(u"set_wire_length"_s, {{u"from"_s, row[u"from"]}, {u"to"_s, row[u"to"]}, {u"length"_s, length}});
        m_panel->tellProblem(isDone ? QString() : problem());
    };
    connect(panel, &WiringPanel::lengthTyped, this, [setLength](double length) { setLength(length); });
    connect(panel, &WiringPanel::lengthCleared, this, [setLength] { setLength(QJsonValue()); });
    if (auto *status = host.modes.find<StatusBlock>()) {
        status->add(*this, {[this] { return toRoute(); }, nullptr});
        connect(m_wires, &LooseWires::listRead, status, &StatusBlock::refresh);
    }
    start();
}

std::optional<QString> WiringMode::hint() const {
    if (!isShown())
        return {};
    return m_first.isEmpty() ? tr("Click a pin, then where it goes, or choose a preset.") : tr("Click where the wire goes, or press Esc to drop the first pin.");
}

/** What the boards still have to join, unless the open board counts it. */
// trace: R-ELEC-032.C7
QList<StatusBlock::Count> WiringMode::toRoute() const {
    const int count = m_wires->list()[u"to_route"].toInt();
    const auto *board = m_host.modes.find<BoardMode>();
    if (count == 0 || (board && board->countsConnections()))
        return {};
    return {{.count = count, .text = tr("%1 to route").arg(count), .spoken = count == 1 ? tr("1 connection to route") : tr("%1 connections to route").arg(count)}};
}

/** The wires read the list themselves after each change. */
void WiringMode::read() {
    presets().read({});
    show();
}

void WiringMode::turned(bool isOpen) {
    m_wires->setPicking(isOpen);
    m_first.clear();
    m_wires->setFirst({});
    m_wires->setLit(-1);
    m_panel->showFirst({});
    m_panel->tellProblem({});
    if (!isOpen)
        delete m_dialog;
}

// trace: SCR-ELEC-06.E1, E5
void WiringMode::show() {
    if (!isShown())
        return;
    const auto &list = m_wires->list();
    const auto rows = list[u"rows"].toArray();
    {
        const QSignalBlocker quiet(table());
        table().setRowCount(0);
        int at = -1;
        for (const auto &row : rows) {
            const bool isKnown = !row[u"length"].isNull();
            const auto length = isKnown ? exactLength(m_host.project, row[u"length"].toDouble()) : u"–"_s;
            const auto net = row[u"net_name"].toString();
            const int number = CutTables::addRow(table(),
                                                 {row[u"from_label"].toString(), row[u"to_label"].toString(), net, row[u"typed"].toBool() ? tr("%1 · typed").arg(length) : length,
                                                  isKnown ? pin_words::lengthText(m_host.project, row[u"with_spare"].toDouble()) : u"–"_s},
                                                 isKnown ? QString() : tr("Place both parts in the model, or type the length."));
            if (row[u"from"].toString() == m_chosenFrom && row[u"to"].toString() == m_chosenTo)
                at = number;
        }
        if (at >= 0)
            table().selectRow(at);
        m_wires->setLit(at);
    }
    const int unknown = list[u"unknown"].toInt();
    const auto count = rows.size() == 1 ? tr("1 connection") : tr("%1 connections").arg(rows.size());
    auto total = tr("%1 · %2 with spare").arg(count, pin_words::lengthText(m_host.project, list[u"with_spare"].toDouble()));
    if (unknown > 0)
        total = tr("%1 · %2 without a length").arg(total).arg(unknown);
    below().total().setText(total);
    QList<LooseWires::Pin> pins;
    const auto all = list[u"pins"].toArray();
    for (const auto &pin : all)
        pins << LooseWires::Pin{.id = pin[u"pin"].toString(), .label = pin[u"label"].toString()};
    m_panel->showPins(pins);
    m_panel->showConnection(chosen());
    m_panel->cable().showList(list, chosen());
}

QJsonObject WiringMode::chosen() const {
    const auto rows = table().selectionModel()->selectedRows();
    return rows.isEmpty() ? QJsonObject() : m_wires->list()[u"rows"][rows.first().row()].toObject();
}

void WiringMode::showRow() {
    const auto row = chosen();
    m_chosenFrom = row[u"from"].toString();
    m_chosenTo = row[u"to"].toString();
    m_panel->showConnection(row);
    m_panel->cable().showList(m_wires->list(), row);
    m_wires->setLit(table().currentRow());
}

// trace: SCR-ELEC-06.I2
void WiringMode::pick(const QString &pin) {
    if (!m_first.isEmpty() && pin != m_first) {
        join(m_first, pin);
        return;
    }
    m_first = m_first.isEmpty() ? pin : QString(); // a second click on the same pin drops it
    m_wires->setFirst(m_first);
    m_panel->showFirst(m_first);
    m_panel->tellProblem({});
    announce();
}

/** Joins two pins; when it is refused, the first one stays for another try. */
// trace: R-ELEC-031.C2
void WiringMode::join(const QString &from, const QString &to) {
    if (!execute(u"connect_wire"_s, {{u"from"_s, from}, {u"to"_s, to}})) {
        m_panel->tellProblem(problem());
        return;
    }
    m_first.clear();
    m_wires->setFirst({});
    m_panel->showFirst({});
    m_panel->tellProblem({});
    announce();
}

// trace: SCR-ELEC-06.I3
void WiringMode::remove() {
    const auto row = chosen();
    if (row.isEmpty())
        return;
    m_panel->tellProblem(execute(u"delete_loose_wire"_s, {{u"from"_s, row[u"from"]}, {u"to"_s, row[u"to"]}}) ? QString() : problem());
}

void WiringMode::paste() {
    delete m_dialog;
    m_dialog = new PastePinsDialog(m_host.project, QGuiApplication::clipboard()->text(), m_host.viewport.window());
    m_dialog->setAttribute(Qt::WA_DeleteOnClose);
    m_dialog->open();
}

/** The row under the pointer shows its wire; without one the chosen row does. Esc drops the first pin, before it ends the tool. */
bool WiringMode::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::Leave && watched == table().viewport())
        m_wires->setLit(chosen().isEmpty() ? -1 : table().currentRow());
    const bool isKey = event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress;
    if (isKey && !m_first.isEmpty() && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
        event->accept(); // or the shortcut that ends every tool would take it
        if (event->type() == QEvent::KeyPress)
            pick(m_first);
        return true;
    }
    return CircuitTool::eventFilter(watched, event);
}
