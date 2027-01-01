/**
 * @file
 * The part of BoardMode that changes the board: the fixes of the check, the previews while something is drawn, the commands and the
 * context menus.
 */
#include "board_mode.h"

#include "board_paper.h"
#include "board_words.h"
#include "length_field.h"
#include "project.h"
#include "sketch_command.h"
#include "tool_register.h"

#include <QJsonArray>
#include <QMenu>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** The part that an item of a finding belongs to: "U1" of "U1.D9"; empty for copper, holes and areas. */
QString partOf(const BoardPaper &paper, const QString &item) {
    const auto part = item.section(u'.', 0, 0);
    return paper.part(part).isEmpty() ? QString() : part;
}

} // namespace

// The check and its fixes -----------------------------------------------------------------------------------------------------------

BoardFix BoardMode::twoLayers() {
    return {tr("Use 2 layers"), [this] { change(u"set_board"_s, {{u"copper"_s, 2}}); }};
}

// trace: SCR-ELEC-02.I6, UXR-ELEC-003.C1, C2
void BoardMode::openFinding(const QJsonObject &row) {
    if (!isShown())
        return;
    auto &paper = m_page->paper();
    if (row[u"kind"].isString()) {
        paper.showPlace({row[u"x"].toDouble(), row[u"y"].toDouble()});
        const auto items = row[u"items"].toArray();
        const auto trace = std::ranges::find_if(items, [](const auto &one) { return one.toString().startsWith("trace-"_L1); });
        const auto item = (trace == items.end() ? items.first() : *trace).toString(), part = partOf(paper, item); // a trace is what one moves
        paper.select(part.isEmpty() ? item : part);
        m_page->say(board_words::findingText(m_host.project, m_board, row), fixesOf(row));
        return;
    }
    const auto start = row[u"start"].toArray(), end = row[u"end"].toArray();
    if (start.size() == 2 && end.size() == 2)
        paper.showPlace({(start[0].toDouble() + end[0].toDouble()) / 2, (start[1].toDouble() + end[1].toDouble()) / 2});
    QList<BoardFix> fixes{{tr("Route it"), [this] { m_host.tools.start(u"route"_s); }}};
    if (const auto net = row[u"net"].toString(); hasOpenConnection(net))
        fixes.append({assistFix(net), {tr("Make jumper"), [this, net, from = row[u"from"], to = row[u"to"]] { seekJumper({{u"from"_s, from}, {u"to"_s, to}}, net); }}});
    m_page->say(board_words::airwireText(row), fixes);
}

QList<BoardFix> BoardMode::fixesOf(const QJsonObject &finding) {
    const auto &paper = m_page->paper();
    const auto kind = finding[u"kind"].toString();
    const auto items = finding[u"items"].toArray();
    const auto first = items.first().toString();
    if (kind == "trace_width"_L1) {
        const auto width = finding[u"required"].toDouble();
        return {{tr("Make it %1").arg(exactLength(m_host.project, width)), [this, first, width] { change(u"change_trace"_s, {{u"trace"_s, first}, {u"width"_s, width}}); }}};
    }
    if (kind == "no_copper"_L1) {
        const auto part = partOf(paper, first);
        const auto side = paper.part(part)[u"side"].toString() == "top"_L1 ? u"bottom"_s : u"top"_s;
        return {{tr("Flip the part"), [this, part, side] { change(u"place_on_board"_s, {{u"part"_s, part}, {u"side"_s, side}}); }}, twoLayers()};
    }
    for (const auto &item : items)
        if (const auto trace = paper.trace(item.toString()); !trace.isEmpty())
            return {{tr("Re-route %1").arg(trace[u"shown"].toString()), [this, id = item.toString()] { reroute({{u"items"_s, QJsonArray{id}}}); }},
                    {tr("Make jumper"), [this, id = item.toString(), net = trace[u"net"].toString()] { seekJumper({{u"trace"_s, id}}, net); }}};
    for (const auto &item : items)
        if (const auto part = partOf(paper, item.toString()); !part.isEmpty())
            return {{tr("Move %1").arg(part), [this, part] { hold({{u"part"_s, part}}); }}};
    return {{tr("Delete it"), [this, first] { change(u"delete_board_items"_s, {{u"items"_s, QJsonArray{first}}}); }}};
}

// Drawing ---------------------------------------------------------------------------------------------------------------------------

/** While an answer is worked out, only the newest question waits: a new one would cancel it, and nothing would ever be shown. */
void BoardMode::askPreview(const QString &view, const QJsonObject &args) {
    Question question{.view = view, .args = args};
    question.args[u"layout"_s] = m_layout;
    if (m_trace.isRunning() || m_spot.isRunning() || m_legs.isRunning())
        m_next = std::move(question);
    else
        startPreview(question);
}

void BoardMode::startPreview(const Question &question) {
    auto &reader = question.view == "trace_preview"_L1 ? m_trace : question.view == "hole_preview"_L1 ? m_legs : m_spot;
    if (!reader.read(question.args))
        takePreview({});
}

// trace: UXR-ELEC-003.C3
void BoardMode::takePreview(const QJsonObject &answer) {
    const auto next = std::exchange(m_next, std::nullopt);
    // What is asked next goes first, as the paper may ask for a command once it has the last answer.
    if (next)
        startPreview(*next);
    if (isProto()) {
        if (m_page->paper().isBusy())
            m_panel->showHeld(answer);
        m_page->paper().setPreview(answer, !next); // which says at the pointer what is wrong
        if (const auto note = m_page->paper().note(); m_page->paper().isBusy() && note != m_spoken) {
            m_spoken = note;
            m_page->paper().say(note.isEmpty() ? board_words::legsText(answer) : note);
        }
        return;
    }
    sayPreview(answer);
    m_page->paper().setPreview(answer, !next);
}

void BoardMode::sayPreview(const QJsonObject &answer) {
    auto &paper = m_page->paper();
    if (!paper.isBusy())
        return;
    QString words;
    QList<BoardFix> fixes;
    const BoardFix undo{tr("Undo last bend"), [this] { m_page->paper().takeBendBack(); }};
    const auto start = answer[u"start"].toObject(), end = answer[u"end"].toObject();
    const auto finish = answer[u"finish"].toString();
    const auto faults = answer[u"faults"].toArray();
    if (const auto problem = answer[u"problem"].toString(); !problem.isEmpty()) {
        words = board_words::withoutCode(problem);
        if (paper.isRouting())
            fixes = {undo};
        if (const auto part = paper.draggedPart(); isTied(part, true)) { // this stays when the part is let go and goes back
            m_hasPreviewWords = false;
            m_page->say(words, {letGoFix(part)});
            return;
        }
    } else if (finish == "other_net"_L1) {
        words = tr("This trace is %1 and ends on %2, which must not touch it.").arg(start[u"shown"].toString(), end[u"shown"].toString());
        fixes = {undo};
    } else if (!faults.isEmpty()) {
        words = board_words::findingText(m_host.project, m_board, faults.first().toObject());
        if (paper.isRouting())
            fixes = {undo};
    } else if (finish == "unconnected"_L1) { // A-ELEC-1 K2: the circuit never changes without a question
        words = tr("%1 and %2 are not connected in the circuit yet.").arg(start[u"pin"].toString(), end[u"pin"].toString());
        fixes = {{tr("Connect and finish"), [this] { m_page->paper().finishTrace(true); }}, undo};
    }
    if (words.isEmpty() && !m_hasPreviewWords)
        return;
    m_hasPreviewWords = !words.isEmpty();
    m_page->say(words, fixes);
}

bool BoardMode::execute(const QString &type, QJsonObject args) {
    if (type != "set_part_value"_L1) // which is of the circuit, not of a board
        args[u"layout"_s] = m_layout;
    if (type == "add_board_hole"_L1)
        args[u"diameter"_s] = m_panel->holeDiameter();
    m_hasPreviewWords = false;
    const auto before = m_board[u"connections"].toArray();
    if (m_host.project.execute(commandText(type, args, newId()))) {
        m_page->say({});
        if (type == "delete_wire"_L1)
            offerRemoval(args);
        else if (type == "add_wire"_L1 || type == "solder_bridge"_L1 || type == "cut_strip"_L1)
            tellNewConnection(before);
        return true;
    }
    tellRefusal(type, args);
    return false;
}

/** What the paper drew: it hears whether the board has it. */
void BoardMode::drawn(const QString &type, const QJsonObject &args) {
    if (execute(type, args))
        m_page->paper().accepted();
    else
        m_page->paper().refused();
}

/** A change from the panel, a menu or a fix, which leaves what is being drawn alone. */
void BoardMode::change(const QString &type, const QJsonObject &args) {
    if (!execute(type, args))
        showPanel(); // the field shows what was typed
}

// trace: UXR-ELEC-003.C2, R-ELEC-008.C7, R-ELEC-009.C5
void BoardMode::tellRefusal(const QString &type, const QJsonObject &args) {
    const auto problem = m_host.project.problem();
    QList<BoardFix> fixes;
    const auto rules = m_board[u"rules"].toObject();
    if (problem.startsWith("below_bit_minimum"_L1)) {
        const bool isGap = args.contains(u"clearance"_s);
        const auto least = rules[isGap ? u"least_clearance" : u"least_width"].toDouble();
        auto again = args;
        again[isGap ? u"clearance"_s : u"width"_s] = least;
        fixes = {{tr("Use %1").arg(exactLength(m_host.project, least)), [this, type, again] {
                      if (type == "add_trace"_L1)
                          drawn(type, again);
                      else
                          change(type, again);
                  }}};
    } else if (m_board[u"copper"].toInt() == 1 && (type == "add_via"_L1 || args[u"via"].toBool() || args[u"layer"].toString() == "top"_L1)) {
        fixes = {twoLayers()};
    } else if (const auto part = args[u"part"].toString(); type == "place_on_board"_L1 && isTied(part, true)) {
        fixes = {letGoFix(part)};
    }
    m_page->say(board_words::withoutCode(problem), fixes);
}

// trace: SCR-ELEC-02.I6
void BoardMode::reroute(const QJsonObject &what) {
    change(u"delete_board_items"_s, what);
    m_host.tools.start(u"route"_s);
}

void BoardMode::hold(const QJsonObject &what) {
    if (isLinked()) {
        tellReadOnly();
        return;
    }
    if (m_host.tools.active() != "place_part"_L1)
        m_host.tools.endActive();
    auto &paper = m_page->paper();
    paper.setTool(BoardPaper::Tool::Select);
    m_page->say({});
    paper.hold(what);
    paper.setFocus();
}

void BoardMode::showMenu(const QString &id, const QPoint &at, const QPointF &place) {
    if (isProto()) {
        showProtoMenu(id, at, place);
        return;
    }
    if (isLinked()) // nothing in the menu could be done
        return;
    auto &paper = m_page->paper();
    auto *menu = new QMenu(m_page);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName(u"boardMenu"_s);
    const QJsonObject item{{u"items"_s, QJsonArray{id}}};
    const auto trace = paper.trace(id), copper = trace.isEmpty() ? paper.entry(u"vias", id) : trace;
    if (!copper.isEmpty()) {
        const auto net = copper[u"net"].toString();
        menu->addAction(tr("Delete and re-route %1").arg(copper[u"shown"].toString()), this, [this, net] { reroute({{u"net"_s, net}}); });
        if (hasOpenConnection(net) && !m_assisted)
            menu->addAction(tr("Assist: route the rest of %1").arg(copper[u"shown"].toString()), this, [this, net] { assist(net); });
        const bool locked = copper[u"locked"].toBool();
        menu->addAction(locked ? tr("Unlock") : tr("Lock"), this,
                        [this, id, locked] { change(u"lock_traces"_s, {{u"traces"_s, QJsonArray{id}}, {u"locked"_s, !locked}}); });
        if (!trace.isEmpty())
            menu->addAction(tr("Add a via here"), this, [this, net, place] { change(u"add_via"_s, {{u"net"_s, net}, {u"x"_s, place.x()}, {u"y"_s, place.y()}}); });
    }
    addJumperActions(*menu, id, place);
    if (id.isEmpty()) { // a connection still to make, or a place where a net is lit
        if (menu->isEmpty())
            menu->deleteLater();
        else
            menu->popup(at);
        return;
    }
    if (paper.part(id).isEmpty()) {
        menu->addAction(tr("Delete"), this, [this, item] { change(u"delete_board_items"_s, item); });
    } else {
        menu->addAction(tr("Place from case"), this, [this, id] { pickOpening(id); });
        if (isTied(id, false))
            menu->addAction(tr("Let go of the case"), this, letGoFix(id).run);
        menu->addAction(tr("Take off the board"), this, [this, id] { change(u"take_off_board"_s, {{u"part"_s, id}}); });
    }
    menu->popup(at);
}
