/**
 * @file
 * The part of BoardMode that makes a breadboard from the circuit (R-ELEC-045) and changes how the schematic looks (R-ELEC-046). What
 * takes long is worked out beside the window first; the command that follows finds it ready.
 */
#include "board_mode.h"

#include "board_paper.h"
#include "board_words.h"
#include "circuit_panel.h"
#include "circuit_views.h"
#include "project.h"
#include "schematic_paper.h"
#include "selection.h"
#include "sketch_command.h"
#include "tool_register.h"

#include <QJsonArray>

#include <algorithm>
#include <chrono>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** What takes shorter than this says nothing before its result. */
constexpr std::chrono::milliseconds PATIENCE{300};

/** Whether a kind of board is a breadboard; the others have holes too, but nothing joins them in rows of five beside a channel. */
bool isBreadboard(const QString &type) { return type.startsWith("breadboard"_L1); }

} // namespace

void BoardMode::joinBreadboard() {
    m_planPatience.setParent(this);
    m_planPatience.setObjectName(u"planPatience"_s);
    m_planPatience.setSingleShot(true);
    m_planPatience.setInterval(PATIENCE);
    connect(&m_planPatience, &QTimer::timeout, this, [this] {
        if (m_plansFor || m_tidies)
            m_page->say(m_tidies ? tr("Putting the symbols in order…") : tr("Finding a place for every part and wire…"), {{tr("Stop"), [this] { stopPlan(); }}});
    });
    auto &views = m_page->views();
    connect(&views, &CircuitViews::breadboardWanted, this, &BoardMode::askBreadboard);
    connect(&views, &CircuitViews::tidyWanted, this, &BoardMode::askTidy);
    connect(&views, &CircuitViews::styleWanted, this, [this](const QString &style) {
        if (!changeCircuit(u"set_symbol_style"_s, {{u"style"_s, style}}))
            m_page->views().showStyle(m_page->views().schematic().drawing()[u"style"].toString());
    });
    connect(this, &BoardMode::boardRead, this, &BoardMode::readMissing);
    connect(&m_host.selection, &Selection::changed, this, &BoardMode::markSelected);
}

QString BoardMode::typeOf(const QString &layout) const {
    const auto layouts = m_circuit[u"layouts"].toArray();
    const auto found = std::ranges::find_if(layouts, [&layout](const auto &one) { return one[u"id"].toString() == layout; });
    return found == layouts.end() ? QString() : (*found)[u"type"].toString();
}

/** What can be made from the circuit in the views that are open. */
// trace: R-ELEC-045.C6, SCR-ELEC-01.S9
void BoardMode::showBreadboardButtons() {
    auto &views = m_page->views();
    views.offerBreadboard(hasParts());
    const bool isOpen = viewOf(m_layout) == CircuitView::Breadboard && isInView(CircuitView::Breadboard) && hasParts();
    if (!isOpen)
        views.setBreadboardButton({}, {});
    else if (isBreadboard(typeOf(m_layout)))
        views.setBreadboardButton(tr("Draw again…"), tr("Makes this breadboard new from the circuit. You are asked first"));
    else
        views.setBreadboardButton(tr("Show as breadboard"), tr("Opens your circuit on a breadboard, and makes one if there is none"));
}

// trace: R-ELEC-045.C1, C6
void BoardMode::askBreadboard() {
    if (m_plansFor || m_tidies)
        return; // a second click is no wish to begin again
    m_host.tools.endActive();
    const auto open = viewOf(m_layout) ? m_layout : QString();
    if (isInView(CircuitView::Breadboard) && isBreadboard(typeOf(open))) {
        m_page->say(tr("Draw this breadboard again? The parts and wires on it are replaced, also those you placed or moved. Undo brings them back."),
                    {{tr("Draw again"), [this, open] { planBreadboard(open); }}, {tr("Keep it"), [this] { m_page->say({}); }}});
        return;
    }
    QString there = m_last.value(CircuitView::Breadboard);
    if (!isBreadboard(typeOf(there))) {
        there.clear();
        const auto layouts = m_circuit[u"layouts"].toArray();
        for (const auto &one : layouts)
            if (isBreadboard(one[u"type"].toString()))
                there = one[u"id"].toString();
    }
    if (there.isEmpty())
        planBreadboard({});
    else
        this->open(there);
}

void BoardMode::planBreadboard(const QString &layout) {
    m_page->paper().giveUp();
    m_page->say({});
    m_plansFor = layout;
    m_planPatience.start();
    if (!m_planner.read({}))
        takePlan({});
    announce();
}

/** Ends what is worked out without a word; says whether there was something. */
bool BoardMode::dropPlan() {
    m_planPatience.stop();
    m_planner.cancel();
    m_tidyReader.cancel();
    const bool wasTidying = std::exchange(m_tidies, false);
    return std::exchange(m_plansFor, std::nullopt).has_value() || wasTidying;
}

void BoardMode::stopPlan() {
    if (dropPlan())
        m_page->say(tr("Stopped. Nothing has changed."));
    announce();
}

// trace: R-ELEC-045.C1, C4, C5
void BoardMode::takePlan(const QJsonObject &plan) {
    const auto wanted = m_plansFor;
    dropPlan();
    if (!wanted)
        return;
    announce();
    if (plan.isEmpty()) {
        m_page->say(tr("The breadboard could not be worked out. Nothing has changed."));
        return;
    }
    if (const auto problem = plan[u"problem"].toString(); !problem.isEmpty()) {
        m_page->say(board_words::withoutCode(problem));
        return;
    }
    if (!changeCircuit(u"show_as_breadboard"_s, wanted->isEmpty() ? QJsonObject() : QJsonObject{{u"layout"_s, *wanted}}))
        return;
    followProject(); // the page knows the new layout at once
    QString made = *wanted;
    const auto layouts = m_circuit[u"layouts"].toArray();
    if (made.isEmpty() && !layouts.isEmpty())
        made = layouts.last()[u"id"].toString();
    open(made);
    QStringList words{tr("This breadboard is yours to change. It does not follow later changes of the circuit board.")};
    const auto missing = plan[u"left_out"].toArray();
    if (missing.size() == 1)
        words << tr("%1 is not shown; the properties say why.").arg(missing.first()[u"part"].toString());
    else if (!missing.isEmpty())
        words << tr("%1 parts are not shown; the properties say which and why.").arg(missing.size());
    if (const int unmade = plan[u"unmade"].toInt(); unmade == 1)
        words << tr("1 connection is still open, as there was no hole left for its wire.");
    else if (unmade > 1)
        words << tr("%1 connections are still open, as there was no hole left for their wires.").arg(unmade);
    m_page->say(words.join(u' '));
}

/** Asks why parts of the circuit are not on the breadboard that is open. */
// trace: R-ELEC-045.C4
void BoardMode::readMissing() {
    if (isProto() && isBreadboard(m_board[u"type"].toString()) && !m_board[u"unplaced"].toArray().isEmpty()) {
        m_missingReader.read({});
        return;
    }
    m_missingReader.cancel();
    m_panel->showMissing({});
}

// The schematic ---------------------------------------------------------------------------------------------------------------------

bool BoardMode::changeCircuit(const QString &type, const QJsonObject &args) {
    if (m_host.project.execute(commandText(type, args, newId()))) {
        m_page->say({});
        return true;
    }
    m_page->say(board_words::withoutCode(m_host.project.problem()));
    return false;
}

// trace: R-ELEC-046.C7, SCR-ELEC-03.E5
void BoardMode::askTidy() {
    if (m_plansFor || m_tidies)
        return;
    const auto run = [this] {
        m_page->say({});
        m_tidies = true;
        m_planPatience.start();
        if (!m_tidyReader.read({{u"tidy"_s, true}}))
            takeTidy({});
        announce();
    };
    m_page->say(tr("This moves symbols you placed."), {{tr("Tidy layout"), run}, {tr("Keep them"), [this] { m_page->say({}); }}});
}

void BoardMode::takeTidy(const QJsonObject &drawing) {
    const bool isWanted = m_tidies;
    dropPlan();
    if (!isWanted)
        return;
    announce();
    if (drawing.isEmpty())
        m_page->say(tr("The symbols could not be put in order. Nothing has changed."));
    else if (changeCircuit(u"tidy_schematic"_s, {}))
        m_page->views().schematic().fit();
}

/** A part that is selected in the 3D view lights up in the views of the circuit too. */
// trace: UXR-ELEC-001.C1
void BoardMode::markSelected() {
    const auto &items = m_host.selection.items();
    if (items.empty() || std::ranges::any_of(items, [&items](const auto &item) { return item.body != items.front().body; }))
        return;
    const auto body = QString::fromStdString(items.front().body);
    const auto parts = m_circuit[u"parts"].toArray();
    for (const auto &part : parts)
        if (!body.isEmpty() && part[u"body"].toString() == body)
            setMark({.part = part[u"designator"].toString()});
}
