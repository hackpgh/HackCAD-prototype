/**
 * @file
 * The part of BoardMode that asks for route assist (R-ELEC-012, UXR-ELEC-003): it looks for a way beside the window, puts what it found
 * on the board as one step, and says what it could not route and why. Only a board that is still as it was when the search began is changed.
 */
#include "board_mode.h"

#include "board_paper.h"
#include "board_words.h"

#include <QJsonArray>

#include <algorithm>
#include <chrono>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** A search that ends sooner than this says nothing before its result. */
constexpr std::chrono::milliseconds PATIENCE{300};

/** The parts of the connections left out whose place is not on the board, each once. */
QStringList partsMissing(const BoardPaper &paper, const QJsonArray &open) {
    QStringList parts;
    for (const auto &one : open)
        for (const auto *end : {"from", "to"}) {
            const auto part = one[QLatin1StringView(end)].toString().section(u'.', 0, 0);
            if (paper.part(part).isEmpty() && !parts.contains(part))
                parts << part;
        }
    return parts;
}

} // namespace

void BoardMode::joinAssist() {
    m_patience.setParent(this);
    m_patience.setObjectName(u"assistPatience"_s);
    m_patience.setSingleShot(true);
    m_patience.setInterval(PATIENCE);
    connect(m_panel, &BoardPanel::assistWanted, this, &BoardMode::assist);
    connect(m_panel, &BoardPanel::stopWanted, this, &BoardMode::stopAssist);
    connect(&m_patience, &QTimer::timeout, this, [this] {
        if (!m_assisted)
            return;
        m_panel->setSearching(m_assisted);
        const auto words = m_assisted->isEmpty()      ? tr("Looking for shorter ways…")
                           : m_jumperPlan.isRunning() ? tr("Looking for a place for a jumper for %1…").arg(nameOfNet(*m_assisted))
                                                      : tr("Looking for a way for %1…").arg(nameOfNet(*m_assisted));
        m_page->say(words, {{tr("Stop"), [this] { stopAssist(); }}});
    });
}

QString BoardMode::nameOfNet(const QString &net) const {
    const auto nets = m_circuit[u"nets"].toArray();
    for (const auto &one : nets)
        if (!net.isEmpty() && one[u"id"].toString() == net)
            return one[u"shown"].toString();
    return {};
}

bool BoardMode::hasOpenConnection(const QString &net) const {
    const auto wires = m_board[u"airwires"].toArray();
    return std::ranges::any_of(wires, [&net](const auto &wire) { return wire[u"net"].toString() == net && wire[u"start"].isArray() && wire[u"end"].isArray(); });
}

BoardFix BoardMode::assistFix(const QString &net) {
    return {tr("Assist"), [this, net] { assist(net); }};
}

/** Reads the board for a search that may change it later; false when none can begin. A net has its search until dropSearch(). */
bool BoardMode::beginSearch(const QString &net) {
    if (m_assisted || m_isNew || isProto() || isLinked() || !isShown())
        return false; // a second click is not a wish to begin again
    m_page->paper().giveUp();
    m_page->say({});
    readNow();
    if (m_board.isEmpty())
        return false;
    m_assisted = net;
    m_assistedBoard = m_board;
    m_patience.start();
    return true;
}

/** Looks for a way for the open connections of a net; for an empty one, for shorter ways for all traces that are not locked. */
// trace: R-ELEC-012.C1, C8, SCR-ELEC-02.I5, I6
void BoardMode::assist(const QString &net) {
    if (!beginSearch(net))
        return;
    QJsonObject args{{u"layout"_s, m_layout}};
    if (!net.isEmpty())
        args[u"net"_s] = net;
    if (!m_assist.read(args))
        takeRoutes({});
    announce();
}

/** Ends the search without a word; gives the net that it was for. */
std::optional<QString> BoardMode::dropSearch() {
    dropPlan();
    m_patience.stop();
    for (auto *reader : {&m_assist, &m_jumperPlan, &m_jumperTrace})
        reader->cancel();
    m_assistedBoard = {};
    const auto net = std::exchange(m_assisted, std::nullopt);
    if (net && m_panel)
        m_panel->setSearching({});
    return net;
}

// trace: R-ELEC-012.C7
void BoardMode::stopAssist() {
    if (dropSearch())
        m_page->say(tr("Stopped. The board is as it was."));
    announce();
}

// trace: R-ELEC-012.C8, SCR-ELEC-02.I5
void BoardMode::takeRoutes(const QJsonObject &answer) {
    const auto before = m_assistedBoard;
    const auto searched = dropSearch();
    if (!searched)
        return;
    const auto &net = *searched;
    announce();
    if (answer.isEmpty()) {
        m_page->say(tr("The search did not work. The board is as it was."), {assistFix(net)});
        return;
    }
    if (const auto problem = answer[u"problem"].toString(); !problem.isEmpty()) {
        m_page->say(board_words::withoutCode(problem));
        return;
    }
    readNow();
    if (m_board != before) {
        m_page->say(tr("The board changed while a way was looked for, so nothing was added."), {{tr("Look again"), [this, net] { assist(net); }}});
        return;
    }
    const auto open = answer[u"open"].toArray();
    const auto lost = std::ranges::find_if(open, [](const auto &one) { return one[u"reason"].toString() != "unplaced"_L1; });
    if (lost != open.end()) {
        tellNoWay(net, lost->toObject());
        return;
    }
    const auto missing = partsMissing(m_page->paper(), open);
    const auto rest = missing.isEmpty()     ? QString()
                      : missing.size() == 1 ? tr("%1 is not on the board, so its connection stays open.").arg(missing.first())
                                            : tr("%1 are not on the board, so their connections stay open.").arg(board_words::namesText(missing));
    const auto change = answer[u"change"].toObject();
    if (std::ranges::all_of(change, [](const auto &list) { return list.toArray().isEmpty(); })) {
        m_page->say(net.isEmpty() ? tr("The traces that are not locked cannot get shorter.") : !rest.isEmpty() ? rest : tr("Every connection of %1 is made.").arg(nameOfNet(net)));
        return;
    }
    QJsonObject args{{u"change"_s, change}};
    if (!net.isEmpty())
        args[u"net"_s] = net;
    if (!execute(u"apply_routes"_s, args))
        return;
    m_checks = true; // its result follows with the board, and the panel stays where it is
    const auto moved = change[u"moved"].toArray().size();
    QStringList words{net.isEmpty() ? tr("The traces that are not locked are drawn again, and shorter.") : tr("%1 is routed.").arg(nameOfNet(net))};
    if (moved > 0 && !net.isEmpty())
        words << (moved == 1 ? tr("1 trace of another net made room.") : tr("%1 traces of other nets made room.").arg(moved));
    if (!rest.isEmpty())
        words << rest;
    readNow();
    m_page->say(words.join(u' '));
}

/** Says why a net has no way, and offers what can help. */
// trace: R-ELEC-012.C5, C8, SCR-ELEC-02.S4, UXR-ELEC-003.C1, C2
void BoardMode::tellNoWay(const QString &net, const QJsonObject &open) {
    const auto name = nameOfNet(net), from = open[u"from"].toString(), to = open[u"to"].toString(), reason = open[u"reason"].toString();
    const auto nets = open[u"nets"].toArray(), pins = open[u"pins"].toArray();
    QStringList inTheWay;
    for (const auto &one : nets)
        inTheWay << nameOfNet(one.toString());
    for (const auto &pin : pins)
        inTheWay << pin.toString();
    QString words;
    if (reason == "no_copper"_L1)
        words = tr("No way for %1: %2 or %3 has its pads on a side without copper.").arg(name, from, to);
    else if (reason == "in_the_way"_L1 && !inTheWay.isEmpty())
        words = inTheWay.size() == 1 ? tr("No room for %1. %2 is in the way.").arg(name, inTheWay.first())
                                     : tr("No room for %1. %2 are in the way.").arg(name, board_words::namesText(inTheWay));
    else
        words = tr("No way for %1 from %2 to %3. The edge of the board, a hole or a keep-out area is in the way.").arg(name, from, to);

    QList<BoardFix> fixes;
    QJsonArray locked;
    const auto traces = m_board[u"traces"].toArray();
    for (const auto &trace : traces)
        if (trace[u"locked"].toBool() && nets.contains(trace[u"net"]))
            locked.append(trace[u"id"]);
    if (!locked.isEmpty())
        fixes.append({tr("Unlock them and try again"), [this, net, locked] {
                          if (execute(u"lock_traces"_s, {{u"traces"_s, locked}, {u"locked"_s, false}}))
                              assist(net);
                      }});
    if (m_board[u"copper"].toInt() == 1)
        fixes.append(twoLayers());
    fixes.append({tr("Make jumper"), [this, net, from, to] { seekJumper({{u"from"_s, from}, {u"to"_s, to}}, net); }});
    m_page->say(words, fixes);
}
