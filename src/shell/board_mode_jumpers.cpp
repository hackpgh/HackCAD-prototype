/**
 * @file
 * The part of BoardMode that makes jumpers and turns them into traces again (R-ELEC-018): it looks for the shortest one beside the window,
 * as route assist does, and puts it on the board as one step. Only a board that is still as it was when the search began is changed.
 */
#include "board_mode.h"

#include "board_paper.h"
#include "board_words.h"

#include <QJsonArray>
#include <QMenu>

#include <functional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** The lengths that the menu offers for a jumper that is put down by hand, in tenths of an inch. */
constexpr int BY_HAND[]{2, 3, 4, 5, 6, 8, 10};

} // namespace

void BoardMode::joinJumpers() {
    connect(&m_page->paper(), &BoardPaper::jumperWanted, this, &BoardMode::jumpSelected);
    connect(m_page, &BoardPage::jumperWanted, this, &BoardMode::jumpSelected);
    connect(m_page, &BoardPage::traceWanted, this, [this] { traceInstead(m_page->paper().selected()); });
    connect(m_panel, &BoardPanel::traceWanted, this, &BoardMode::traceInstead);
    connect(m_panel, &BoardPanel::jumperPartWanted, this, &BoardMode::swapJumper);
}

void BoardMode::setJumperPads(const QJsonObject &pads) { m_jumperPads = pads; }

/** What is selected as the view `jumper_plan` takes it: a trace, or a connection still to make; empty for everything else. */
QJsonObject BoardMode::jumperEnds() const {
    const auto &paper = m_page->paper();
    if (!paper.trace(paper.selected()).isEmpty())
        return {{u"trace"_s, paper.selected()}};
    if (paper.selected().isEmpty() && m_mark.pins.size() == 2)
        return {{u"from"_s, m_mark.pins[0]}, {u"to"_s, m_mark.pins[1]}};
    return {};
}

// trace: R-ELEC-018.C10, SCR-ELEC-02.E14, I8
void BoardMode::jumpSelected() {
    if (m_isNew || isProto() || !isShown())
        return;
    if (isLinked()) {
        tellReadOnly();
        return;
    }
    const auto &paper = m_page->paper();
    const auto ends = jumperEnds();
    if (ends.isEmpty())
        m_page->say(paper.jumper(paper.selected()).isEmpty() ? tr("Click a dashed line or a trace first. A jumper takes its place.") : tr("%1 is a jumper already.").arg(paper.selected()));
    else
        seekJumper(ends, ends.contains("trace"_L1) ? paper.trace(paper.selected())[u"net"].toString() : m_mark.net);
}

/** Looks for the shortest jumper for a trace or an open connection of a net. */
// trace: R-ELEC-018.C2, C3
void BoardMode::seekJumper(const QJsonObject &ends, const QString &net) {
    if (!beginSearch(net))
        return;
    m_jumperEnds = ends;
    auto args = m_jumperPads;
    args.insert(u"layout"_s, m_layout);
    for (auto end = ends.begin(); end != ends.end(); ++end)
        args.insert(end.key(), end.value());
    if (!m_jumperPlan.read(args))
        takeJumper({});
    announce();
}

/** Ends the search and says why when nothing came of it; gives whether the board can be changed as `answer` says. */
bool BoardMode::endSearch(const QJsonObject &answer, const std::function<void()> &again) {
    const auto before = m_assistedBoard;
    if (!dropSearch())
        return false;
    announce();
    if (answer.isEmpty()) {
        m_page->say(tr("The search did not work. The board is as it was."), {{tr("Look again"), again}});
        return false;
    }
    if (const auto problem = answer[u"problem"].toString(); !problem.isEmpty()) {
        m_page->say(board_words::withoutCode(problem));
        return false;
    }
    readNow();
    if (m_board == before)
        return true;
    m_page->say(tr("The board changed while a way was looked for, so nothing was added."), {{tr("Look again"), again}});
    return false;
}

// trace: R-ELEC-018.C2, C4, C5
void BoardMode::takeJumper(const QJsonObject &answer) {
    const auto ends = m_jumperEnds;
    const auto net = m_assisted.value_or(QString());
    if (!endSearch(answer, [this, ends, net] { seekJumper(ends, net); }))
        return;
    QJsonObject args{{u"jumper"_s, answer[u"jumper"]}, {u"change"_s, answer[u"change"]}};
    if (const auto trace = ends[u"trace"_s]; trace.isString())
        args.insert(u"trace"_s, trace);
    if (execute(u"make_jumper"_s, args))
        showNewJumper();
}

/** Selects the jumper that was just made and says what it is. */
void BoardMode::showNewJumper() {
    m_checks = true; // its result follows with the board
    readNow();
    const auto made = m_board[u"jumpers"].toArray().last();
    m_page->paper().select(made[u"id"].toString());
    m_page->say(tr("%1 joins %2 with a wire of %3 in on the parts side.").arg(made[u"id"].toString(), made[u"shown"].toString(), board_words::tenthsText(made[u"steps"].toInt())));
}

/** Looks for copper that can take the place of a jumper. */
// trace: R-ELEC-018.C9, SCR-ELEC-02.E14, I8
void BoardMode::traceInstead(const QString &jumper) {
    const auto found = m_page->paper().jumper(jumper);
    if (found.isEmpty() || isLinked() || !beginSearch(found[u"net"].toString()))
        return;
    m_jumperEnds = {{u"jumper"_s, jumper}};
    if (!m_jumperTrace.read({{u"layout"_s, m_layout}, {u"jumper"_s, jumper}}))
        takeTrace({});
    announce();
}

// trace: R-ELEC-018.C9
void BoardMode::takeTrace(const QJsonObject &answer) {
    const auto jumper = m_jumperEnds[u"jumper"].toString();
    if (!endSearch(answer, [this, jumper] { traceInstead(jumper); }))
        return;
    if (!answer[u"made"].toBool()) {
        QStringList inTheWay;
        const auto nets = answer[u"nets"].toArray(), pins = answer[u"pins"].toArray();
        for (const auto &net : nets)
            inTheWay << nameOfNet(net.toString());
        for (const auto &pin : pins)
            inTheWay << pin.toString();
        m_page->say(inTheWay.isEmpty()       ? tr("No room for a trace, so %1 stays. The edge of the board, a hole or a keep-out area is in the way.").arg(jumper)
                    : inTheWay.size() == 1 ? tr("No room for a trace, so %1 stays. %2 is in the way.").arg(jumper, inTheWay.first())
                                           : tr("No room for a trace, so %1 stays. %2 are in the way.").arg(jumper, board_words::namesText(inTheWay)));
        return;
    }
    if (!execute(u"make_trace"_s, {{u"jumper"_s, jumper}, {u"change"_s, answer[u"change"]}}))
        return;
    m_checks = true;
    readNow();
    m_page->say(tr("%1 is a trace now.").arg(jumper));
}

/** Makes a jumper a wire or a resistor of 0 Ω. It gets another name, by which it stays selected. */
// trace: R-ELEC-018.C6
void BoardMode::swapJumper(const QString &jumper, const QString &part) {
    const auto before = m_board[u"jumpers"].toArray();
    if (!execute(u"change_jumper"_s, {{u"jumper"_s, jumper}, {u"part"_s, part}})) {
        showPanel();
        return;
    }
    readNow();
    const auto after = m_board[u"jumpers"].toArray();
    for (const auto &one : after)
        if (!before.contains(one)) {
            m_page->paper().select(one[u"id"].toString());
            break;
        }
}

/** What the menu of a trace, a connection still to make, or an empty place of a net that is lit has about jumpers. */
// trace: R-ELEC-018.C1, SCR-ELEC-02.E14
void BoardMode::addJumperActions(QMenu &menu, const QString &id, const QPointF &place) {
    const auto jumper = m_page->paper().jumper(id);
    if (!jumper.isEmpty()) {
        menu.addAction(tr("Make trace"), this, [this, id] { traceInstead(id); });
        if (jumper[u"resistor"].toBool())
            menu.addAction(tr("Use a wire"), this, [this, id] { swapJumper(id, u"wire"_s); });
        else if (jumper[u"fits"].toBool())
            menu.addAction(tr("Use 0 Ω resistor"), this, [this, id] { swapJumper(id, u"resistor"_s); });
        return;
    }
    if (!jumperEnds().isEmpty())
        menu.addAction(tr("Make jumper"), this, &BoardMode::jumpSelected);
    if (!id.isEmpty() || m_mark.net.isEmpty())
        return;
    const auto net = m_mark.net;
    for (const bool isAcross : {true, false}) {
        auto *lengths = menu.addMenu((isAcross ? tr("Add jumper for %1 here, to the right") : tr("Add jumper for %1 here, upwards")).arg(nameOfNet(net)));
        for (const int steps : BY_HAND)
            lengths->addAction(tr("%1 in").arg(board_words::tenthsText(steps)), this, [this, net, place, isAcross, steps] {
                auto args = m_jumperPads;
                args.insert(u"net"_s, net);
                args.insert(u"x"_s, place.x());
                args.insert(u"y"_s, place.y());
                args.insert(u"rotation"_s, isAcross ? 0 : 90);
                args.insert(u"steps"_s, steps);
                if (execute(u"add_jumper"_s, args))
                    showNewJumper();
            });
    }
}
