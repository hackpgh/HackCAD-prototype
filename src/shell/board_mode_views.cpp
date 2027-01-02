/**
 * @file
 * The part of BoardMode that shows the circuit as a board, a breadboard or a schematic, and lights in all of them what is chosen in one
 * (R-ELEC-014, UXR-ELEC-001). Each view reads the one netlist again after a change; none keeps a copy that is changed.
 */
#include "board_mode.h"

#include "board_paper.h"
#include "circuit_panel.h"
#include "circuit_views.h"
#include "model_tree.h"
#include "project.h"
#include "schematic_paper.h"
#include "tool_register.h"

#include <QJsonArray>
#include <QScopedValueRollback>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

void BoardMode::joinViews() {
    auto &views = m_page->views();
    connect(&views, &CircuitViews::wanted, this, [this](CircuitView view) { setViews(view, std::nullopt); });
    connect(&views, &CircuitViews::besideWanted, this, [this](std::optional<CircuitView> view) { setViews(m_main, view); });
    connect(&views, &CircuitViews::boardWanted, this, [this] { m_host.tools.start(u"board"_s); });
    connect(&views, &CircuitViews::editWanted, this, [this] {
        m_host.tools.endActive();
        open(m_looked);
    });
    connect(&m_page->paper(), &BoardPaper::markPicked, this, [this](const CircuitMark &mark) {
        if (!isLinked())
            setMark(mark);
    });
    connect(&views.looked(), &BoardPaper::markPicked, this, &BoardMode::setMark);
    connect(&views.looked(), &BoardPaper::selectedChanged, this, [this] {
        if (!m_isMarking && !m_page->views().looked().isLinked())
            setMark(m_page->views().looked().markOfSelected());
    });
    connect(&views.schematic(), &SchematicPaper::markPicked, this, &BoardMode::setMark);
    connect(&views.schematic(), &SchematicPaper::readOnlyTried, this, [this] {
        m_triedToEdit = true;
        announce();
    });
    connect(&views.schematic(), &SchematicPaper::symbolMoved, this, [this](const QString &part, const QPoint &to, int turn) {
        if (!changeCircuit(u"move_symbol"_s, {{u"part"_s, part}, {u"at"_s, QJsonArray{to.x(), to.y()}}, {u"turn"_s, turn}}))
            m_page->views().schematic().giveUp();
    });
    connect(&m_host.tree, &ModelTree::schematicWanted, this, [this] {
        m_host.tools.endActive();
        setViews(CircuitView::Schematic, std::nullopt);
    });
    connect(&m_host.tree, &ModelTree::circuitPartChosen, this, [this](const QString &part) { setMark({.part = part}); });
}

// Which views are open -------------------------------------------------------------------------------------------------------------

std::optional<CircuitView> BoardMode::viewOf(const QString &layout) const {
    const auto layouts = m_circuit[u"layouts"].toArray();
    for (const auto &one : layouts)
        if (one[u"id"].toString() == layout)
            return one[u"type"].toString() == "milled"_L1 ? CircuitView::Board : CircuitView::Breadboard;
    return {};
}

QString BoardMode::lastOf(CircuitView view) const {
    if (const auto last = m_last.value(view); viewOf(last) == view)
        return last;
    QString found;
    const auto layouts = m_circuit[u"layouts"].toArray();
    for (const auto &one : layouts)
        if (const auto id = one[u"id"].toString(); viewOf(id) == view)
            found = id;
    return found;
}

bool BoardMode::isBoardInView() const {
    const auto view = viewOf(m_layout);
    return isShown() && !m_isNew && view && isInView(*view);
}

/** Shows one view, or two beside each other. A board that is open stays the one that is edited while it is in view. */
// trace: R-ELEC-014.C1, C2
void BoardMode::setViews(CircuitView main, std::optional<CircuitView> beside) {
    if (beside == main)
        beside.reset();
    const auto shows = [&](CircuitView view) { return main == view || beside == view; };
    const auto edited = viewOf(m_layout);
    const bool stays = edited && shows(*edited);
    if (m_isNew || !stays)
        m_host.tools.endActive(); // it works on a board that goes out of sight
    m_main = main;
    m_beside = beside;
    m_triedToEdit = false;
    auto wanted = stays ? m_layout : QString();
    for (const auto view : {CircuitView::Board, CircuitView::Breadboard})
        if (wanted.isEmpty() && shows(view))
            wanted = lastOf(view);
    if (!wanted.isEmpty()) {
        open(wanted);
        return;
    }
    m_page->paper().giveUp();
    m_page->say({});
    showPage();
    applyMark();
    m_page->setFocus();
}

/** Puts the views in their places, and reads those that are only looked at. */
// trace: R-ELEC-014.C7
void BoardMode::placeViews() {
    if (m_isNew) {
        m_page->showViews({{.view = CircuitView::Board, .shows = CircuitViews::Shows::Edited}});
        return;
    }
    QList<CircuitViews::Pane> panes;
    QString looked;
    const auto add = [&](CircuitView view) {
        auto shows = CircuitViews::Shows::Drawing;
        if (view != CircuitView::Schematic) {
            const auto last = lastOf(view);
            shows = viewOf(m_layout) == view ? CircuitViews::Shows::Edited : last.isEmpty() ? CircuitViews::Shows::Offer : CircuitViews::Shows::Looked;
            if (shows == CircuitViews::Shows::Looked)
                looked = last;
        }
        panes.append({.view = view, .shows = shows});
    };
    add(m_main);
    if (m_beside)
        add(*m_beside);
    m_looked = looked;
    m_page->showViews(panes);
    m_host.tools.holdOne(u"route"_s, isInView(CircuitView::Board) || isInView(CircuitView::Breadboard) ? QString() : tr("Read-only in this version. Change connections on the breadboard or board."));
    holdLinked();
    showBreadboardButtons();
    readViews();
}

void BoardMode::readViews() {
    if (isInView(CircuitView::Schematic))
        m_drawer.read({});
    if (const auto view = viewOf(m_looked))
        (*view == CircuitView::Board ? m_lookedReader : m_lookedProtoReader).read({{u"layout"_s, m_looked}});
}

void BoardMode::takeDrawing(const QJsonObject &drawing) {
    m_page->views().schematic().setDrawing(drawing);
    m_page->views().showStyle(drawing[u"style"].toString());
}

void BoardMode::takeLooked(const QJsonObject &board) {
    if (board[u"layout"].toString() != m_looked)
        return; // of the board that was here before
    {
        const QScopedValueRollback marking(m_isMarking, true);
        auto &paper = m_page->views().looked();
        const bool isOther = paper.board()[u"layout"] != board[u"layout"];
        paper.setBoard(board);
        if (isOther)
            paper.fit();
        paper.setMark(paper.isLinked() ? CircuitMark() : m_mark);
    }
    showSides();
}

/** When the open board was deleted or undone while another view is open, that one stays. */
void BoardMode::leaveLostBoard() {
    if (m_layout.isEmpty() || viewOf(m_layout) || !isShown() || (!m_beside && m_main != CircuitView::Schematic))
        return; // without another view the page closes, once the core has said so
    dropSearch();
    m_layout.clear();
    m_board = {};
    setViews(m_main, m_beside);
}

/** The panels in the properties: that of the open board, and that of what is lit when the board does not tell of it. */
void BoardMode::showSides() {
    if (!m_panel || !m_circuitPanel)
        return;
    const bool isOpen = isShown() && !isUnderMap();
    if (!m_asksHeights)
        m_panel->setVisible(isOpen && (m_isNew || (isBoardInView() && !isLinked())));
    if (m_linkedPanel)
        m_linkedPanel->setVisible(isOpen && isBoardInView() && isLinked());
    QList<QPair<QString, QJsonObject>> boards;
    if (const auto view = viewOf(m_layout); view && !m_board.isEmpty() && !isLinked()) // also while only the schematic is shown
        boards.append({CircuitViews::nameOf(*view), m_board});
    if (const auto view = viewOf(m_looked); view && !m_page->views().looked().isLinked())
        boards.append({CircuitViews::nameOf(*view), m_page->views().looked().board()});
    m_circuitPanel->tell(m_mark, m_circuit, boards);
    m_circuitPanel->setVisible(isOpen && !m_isNew && (isInView(CircuitView::Schematic) || !m_mark.isEmpty()));
}

// What is lit ----------------------------------------------------------------------------------------------------------------------

/** The parts that a choice lights: the part, or all that have a pin on the net. None when the circuit no longer has it. */
QStringList BoardMode::partsOf(const CircuitMark &mark) const {
    QStringList parts;
    const auto all = m_circuit[u"parts"].toArray(), nets = m_circuit[u"nets"].toArray();
    for (const auto &one : all)
        if (one[u"designator"].toString() == mark.part && !mark.part.isEmpty())
            parts << mark.part;
    for (const auto &net : nets) {
        if (mark.net.isEmpty() || net[u"id"].toString() != mark.net)
            continue;
        const auto pins = net[u"pins"].toArray();
        for (const auto &pin : pins)
            if (const auto part = pin.toString().section(u'.', 0, 0); !parts.contains(part))
                parts << part;
    }
    return parts;
}

// trace: R-ELEC-014.C3, UXR-ELEC-001.C1
void BoardMode::setMark(CircuitMark mark) {
    mark.parts = partsOf(mark);
    const auto nets = m_circuit[u"nets"].toArray();
    if (mark.parts.isEmpty() && std::ranges::none_of(nets, [&](const auto &net) { return !mark.net.isEmpty() && net[u"id"].toString() == mark.net; }))
        mark = {}; // it was deleted or undone
    if (std::exchange(m_mark, std::move(mark)) != m_mark)
        m_triedToEdit = false;
    applyMark();
}

/** Tells every view and the model tree what is lit. */
void BoardMode::applyMark() {
    if (m_page) {
        const QScopedValueRollback marking(m_isMarking, true);
        m_page->paper().setMark(isLinked() ? CircuitMark() : m_mark); // its parts can have the names of parts of the circuit
        m_page->views().looked().setMark(m_page->views().looked().isLinked() ? CircuitMark() : m_mark);
        m_page->views().schematic().setMark(m_mark);
    }
    if (m_panel)
        m_panel->showLitNet(m_mark.net, nameOfNet(m_mark.net));
    m_host.tree.showCircuitMark(m_mark.parts);
    showSides();
    announce();
}

/** What to do in the schematic, or in a view without a board; nothing when a board is open, which has its own hints. */
// trace: SCR-ELEC-03.E6, I4
QString BoardMode::drawingHint() const {
    if (m_triedToEdit)
        return tr("Read-only in this version. Change connections on the breadboard or board.");
    if (isBoardInView())
        return {};
    if (!isInView(CircuitView::Schematic))
        return m_main == CircuitView::Breadboard && hasParts() ? tr("Click Show as breadboard to get your circuit on one, or Add board to begin with an empty one") : tr("Click Add board to make one");
    if (!m_mark.part.isEmpty())
        return tr("Drag the part or press an arrow key to move it, press R to turn it. Its lines follow, and the circuit stays the same");
    return tr("Click a part or a line to light it up in every view. Drag the paper to move it, turn the wheel to zoom");
}
