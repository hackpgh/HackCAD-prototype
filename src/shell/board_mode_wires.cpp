/**
 * @file
 * The part of BoardMode that connects on a board with holes (SCR-ELEC-01): the tools for wires, solder and cuts, what helps after a
 * wire is taken away, the menu of a board with holes, and the count in the status block.
 */
#include "board_mode.h"

#include "board_paper.h"
#include "board_words.h"
#include "circuit_export_mode.h"
#include "tool_register.h"

#include <QJsonArray>
#include <QMenu>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

void BoardMode::joinWires() {
    auto &paper = m_page->paper();
    connect(m_page, &BoardPage::toolWanted, this, &BoardMode::useLinkTool);
    connect(&paper, &BoardPaper::nextChanged, this, [this, &paper] { m_panel->showNext(paper.nextConnection()); });
    connect(m_panel, &BoardPanel::styleWanted, &paper, &BoardPaper::setFlexible);
    connect(m_panel, &BoardPanel::nextWanted, this, [this, &paper](int place) {
        useLinkTool(BoardPaper::Tool::Wire);
        paper.setNext(place);
    });
    if (auto *status = m_host.modes.find<StatusBlock>())
        status->add(*this, {[this] { return openConnections(); }, nullptr});
}

/** Wire is a tool of the toolbar; Bridge and Cut strip belong to the boards that have them. */
// trace: SCR-ELEC-01.E12
void BoardMode::useLinkTool(BoardPaper::Tool tool) {
    auto &paper = m_page->paper();
    if (tool == BoardPaper::Tool::Wire) {
        if (m_host.tools.active() != "route"_L1)
            m_host.tools.start(u"route"_s);
    } else {
        m_host.tools.endActive();
        paper.setTool(tool);
        m_page->say({});
    }
    paper.setFocus(); // so that Tab, Enter and the arrows reach the board
    announce();
}

/** What is still to connect on the board that is shown; none when all is, which is worth a word too. */
// trace: R-ELEC-007.C6, SCR-ELEC-01.E14
QList<StatusBlock::Count> BoardMode::openConnections() const {
    if (!isBoardInView() || !isProto() || m_board[u"connections"].toArray().isEmpty())
        return {};
    const int open = m_board[u"unmade"].toInt();
    return {{.count = std::max(open, 1), .text = tr("%1 unmade").arg(open), .spoken = open == 1 ? tr("1 connection still to make") : tr("%1 connections still to make").arg(open)}};
}

void BoardMode::tellStatus() {
    if (auto *status = m_host.modes.find<StatusBlock>())
        status->refresh();
}

/** The wire is gone and its connection is still in the circuit: offers to take that out too. */
// trace: R-ELEC-006.C8, SCR-ELEC-01.I7
void BoardMode::offerRemoval(const QJsonObject &wire) {
    readNow();
    const auto &sheet = m_page->paper().sheet();
    const auto conductor = [&sheet](const QString &hole) {
        const auto *found = sheet.named(hole);
        return found ? sheet.joined(found->group)[u"conductor"].toInt(-1) : -1;
    };
    const int from = conductor(wire[u"from"].toString()), to = conductor(wire[u"to"].toString());
    const auto open = m_page->paper().unmade();
    for (const auto &one : open) {
        const int first = conductor(one[u"from"][u"hole"].toString()), second = conductor(one[u"to"][u"hole"].toString());
        if ((first == from && second == to) || (first == to && second == from)) {
            m_page->say(tr("The wire is gone. %1 is still to be connected.").arg(board_words::connectionText(one)),
                        {{tr("Remove the connection too"), [this, one] { change(u"remove_connection"_s, board_words::endsOf(one)); }}});
            return;
        }
    }
}

/** A wire, solder or a mended strip that joined what the circuit did not have is now part of the circuit: says so, as it would be silent else. */
// trace: R-ELEC-006.C3, SCR-ELEC-01.S8
void BoardMode::tellNewConnection(const QJsonArray &before) {
    readNow();
    const auto now = m_board[u"connections"].toArray();
    if (now.size() <= before.size())
        return;
    const auto ends = [](const QJsonValue &one) { return board_words::endsOf(one.toObject()); };
    const auto added = std::ranges::find_if(now, [&](const auto &one) { return std::ranges::none_of(before, [&](const auto &old) { return ends(old) == ends(one); }); });
    if (added != now.end())
        m_page->say(board_words::newConnectionText(added->toObject()), {{tr("Undo"), [this] {
                        m_page->say({});
                        m_host.project.undo();
                    }}});
}

// trace: SCR-ELEC-01.E15, I8
void BoardMode::showProtoMenu(const QString &id, const QPoint &at, const QPointF &place) {
    const auto &paper = m_page->paper();
    auto *menu = new QMenu(m_page);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName(u"boardMenu"_s);
    if (const auto part = paper.part(id); !part.isEmpty()) {
        const double to = std::fmod(part[u"rotation"].toDouble() + 90, 360);
        menu->addAction(tr("Turn 90°"), this, [this, id, to] { change(u"place_in_holes"_s, {{u"part"_s, id}, {u"rotation"_s, to}}); });
        menu->addAction(tr("Take off the board"), this, [this, id] { change(u"take_off_board"_s, {{u"part"_s, id}}); });
    } else if (const auto wire = paper.wire(id); !wire.isEmpty()) {
        menu->addAction(tr("Delete the wire"), this, [this, wire] { change(u"delete_wire"_s, {{u"from"_s, wire[u"from"]}, {u"to"_s, wire[u"to"]}}); });
    }
    if (const auto connection = paper.connectionAt(place); !connection.isEmpty())
        menu->addAction(tr("Remove connection %1").arg(board_words::connectionText(connection)), this, [this, connection] { change(u"remove_connection"_s, board_words::endsOf(connection)); });
    if (!menu->isEmpty())
        menu->addSeparator();
    if (auto *circuit = m_host.modes.find<CircuitExportMode>()) {
        const auto items = circuit->menuItems();
        for (const auto &item : items)
            menu->addAction(item.action);
    }
    menu->popup(at);
}

/** What the hint line says while something is connected; empty when nothing is. */
// trace: SCR-ELEC-01.I4, I5, I6
QString BoardMode::linkHint() const {
    const auto &paper = m_page->paper();
    switch (paper.tool()) {
    case BoardPaper::Tool::Wire:
        if (paper.isWiring())
            return tr("Click the hole it goes to · Shift+click bends it at a hole · Backspace takes a bend back · Esc stops");
        return paper.nextConnection().isEmpty() ? tr("Click the hole where a wire starts · Esc stops") : tr("Click a hole in each lit strip · Tab skips to the next connection · Esc stops");
    case BoardPaper::Tool::Bridge:
        return tr("Click between two pads to join them, and again to part them · Drag over pads for a trail of solder · Esc stops");
    case BoardPaper::Tool::CutStrip:
        return tr("Click a free hole to cut the strip there, and again to mend it · Esc stops");
    default:
        return {};
    }
}
