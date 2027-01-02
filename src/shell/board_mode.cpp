#include "board_mode.h"

#include "add_board_dialog.h"
#include "board_paper.h"
#include "board_words.h"
#include "case_keeping.h"
#include "circuit_panel.h"
#include "circuit_views.h"
#include "library_details.h"
#include "library_rail.h"
#include "link_texts.h"
#include "linked_banner.h"
#include "linked_panel.h"
#include "model_tree.h"
#include "project.h"
#include "promote_dialog.h"
#include "schematic_paper.h"
#include "sketch_command.h"
#include "step_edit.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QDateTime>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QScopedValueRollback>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int SOON = 60; ///< In ms.

QJsonObject answerOf(const Project &project, const QString &view, const QJsonObject &args) {
    const auto text = project.isClosed() ? std::nullopt : project.query(view, QJsonDocument(args).toJson(QJsonDocument::Compact));
    return text ? QJsonDocument::fromJson(*text).object() : QJsonObject();
}

/** What the chip of a linked board tells in the tree; empty for other boards. */
QString linkedTip(const LinkedBoards &links, const QString &layout) {
    const auto *link = links.find(layout);
    return link ? link_texts::chipTip(*link, QDateTime::currentDateTime()) : QString();
}

} // namespace

BoardMode::BoardMode(const ModeHost &host)
    : m_host(host), m_page(new BoardPage(host.viewport, host.viewport.drawsIntoWindow())), m_panel(new BoardPanel(host.project)), m_circuitPanel(new CircuitPanel),
      m_linkedPanel(new LinkedPanel(host.project)), m_banner(new LinkedBanner),
      m_links(new LinkedBoards(host.project, [this] { return holdsReload(); }, this)),
      m_reader(host.project, u"board"_s, [this](const QJsonObject &board) { takeBoard(board); }),
      m_protoReader(host.project, u"proto_board"_s, [this](const QJsonObject &board) { takeBoard(board); }),
      m_checker(host.project, u"board_check"_s, [this](const QJsonObject &check) { takeCheck(check); }),
      m_trace(host.project, u"trace_preview"_s, [this](const QJsonObject &answer) { takePreview(answer); }),
      m_spot(host.project, u"spot_preview"_s, [this](const QJsonObject &answer) { takePreview(answer); }),
      m_legs(host.project, u"hole_preview"_s, [this](const QJsonObject &answer) { takePreview(answer); }),
      m_drawer(host.project, u"schematic"_s, [this](const QJsonObject &drawing) { takeDrawing(drawing); }),
      m_lookedReader(host.project, u"board"_s, [this](const QJsonObject &board) { takeLooked(board); }),
      m_lookedProtoReader(host.project, u"proto_board"_s, [this](const QJsonObject &board) { takeLooked(board); }),
      m_assist(host.project, u"route_assist"_s, [this](const QJsonObject &answer) { takeRoutes(answer); }),
      m_jumperPlan(host.project, u"jumper_plan"_s, [this](const QJsonObject &answer) { takeJumper(answer); }),
      m_jumperTrace(host.project, u"jumper_trace"_s, [this](const QJsonObject &answer) { takeTrace(answer); }),
      m_caseReader(host.project, u"board_case"_s, [this](const QJsonObject &answer) { takeCase(answer); }),
      m_planner(host.project, u"breadboard_plan"_s, [this](const QJsonObject &plan) { takePlan(plan); }),
      m_missingReader(host.project, u"breadboard_plan"_s, [this](const QJsonObject &plan) { m_panel->showMissing(plan[u"left_out"].toArray()); }),
      m_tidyReader(host.project, u"schematic"_s, [this](const QJsonObject &drawing) { takeTidy(drawing); }) {
    setParent(&host.owner);
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1); // above the free space
    host.properties.insertWidget(host.properties.count() - 2, m_circuitPanel); // above that of the board
    host.properties.insertWidget(host.properties.count() - 1, m_linkedPanel, 1);
    m_panel->hide();
    m_linkedPanel->hide();
    m_circuitPanel->hide();
    m_soon.setSingleShot(true);
    m_soon.setInterval(SOON);
    connect(&m_soon, &QTimer::timeout, this, &BoardMode::read);
    const auto soon = [this] {
        if (isShown() || (!m_layout.isEmpty() && m_asksHeights))
            m_soon.start();
    };
    for (const auto changed : {&Project::changed, &Project::opened, &Project::unitsChanged})
        connect(&host.project, changed, this, soon);
    for (const auto changed : {&Project::changed, &Project::opened})
        connect(&host.project, changed, this, &BoardMode::followProject);
    connect(&host.tree, &ModelTree::boardWanted, this, [this](const QString &layout) {
        m_host.tools.endActive();
        open(layout);
    });
    buildTools();
    joinPage();
    joinPanel();
    joinWires();
    joinViews();
    joinAssist();
    joinJumpers();
    joinCase();
    joinLinks();
    joinBreadboard();
    // The panels over the view close when the window becomes narrow or wide, also with larger letters: this one comes back.
    host.onNarrowChanged([this] { m_opened = (isShown() || m_asksHeights) && m_host.openProperties(true); });
    host.library.setTaker([this](const LibraryInsertion &insertion) {
        if (!isShown() || m_isNew)
            return false;
        if (!isBoardInView()) { // the schematic has no place for it, the board that was open last has
            const auto all = boards();
            if (all.isEmpty())
                return false;
            open(viewOf(m_layout) ? m_layout : all.last().first);
        }
        if (isLinked())
            tellReadOnly();
        else
            hold({{u"library"_s, insertion.part}});
        return true;
    });
    if (auto *steps = host.modes.find<StepEdit>())
        steps->offer(u"board"_s, [this](const QString &step) { // R-HIST-013
            const auto settings = answerOf(m_host.project, u"step_settings"_s, {{u"feature"_s, step}});
            const auto layout = settings[u"settings"][u"layout"].toString();
            if (layout.isEmpty())
                return false;
            open(layout);
            return true;
        });
    join(host.modes);
    followProject();
}

BoardMode::~BoardMode() {
    m_host.library.setTaker({});
    delete m_dialog;
    delete m_promote;
    delete m_page;
    delete m_panel;
    delete m_circuitPanel;
    delete m_linkedPanel;
    delete m_banner;
}

AddBoardDialog *BoardMode::dialog() const { return m_dialog; }

bool BoardMode::isShown() const { return m_page && !m_page->isHidden(); }

bool BoardMode::isBoardTool(const QString &tool) { return tool == "board"_L1 || tool == "place_part"_L1 || tool == "route"_L1 || tool == "design_check"_L1 || tool == "place_from_case"_L1; }

bool BoardMode::hasModules() const { return answerOf(m_host.project, u"modules"_s, {})["checks"_L1].toBool(); }

bool BoardMode::isUnderMap() const { return m_host.tools.active() == "pin_map"_L1; }

bool BoardMode::isReading() const { return m_soon.isActive() || m_next || m_reader.isRunning() || m_protoReader.isRunning() || m_checker.isRunning() || m_trace.isRunning() || m_spot.isRunning() || m_legs.isRunning() || m_drawer.isRunning() || m_lookedReader.isRunning() || m_lookedProtoReader.isRunning() || m_assist.isRunning() || m_jumperPlan.isRunning() || m_jumperTrace.isRunning() || m_caseReader.isRunning() || m_planner.isRunning() || m_missingReader.isRunning() || m_tidyReader.isRunning() || (m_keeping && m_keeping->isRunning()) || m_links->isBusy(); }

// The tools -------------------------------------------------------------------------------------------------------------------------

void BoardMode::buildTools() {
    auto &tools = m_host.tools;
    const auto toSelect = [this] {
        if (m_page)
            m_page->paper().setTool(BoardPaper::Tool::Select);
    };
    tools.build(u"board"_s, [this] {
        if (std::exchange(m_skipsDialog, false))
            beginNew();
        else
            ask({});
    }, [this] { endNew(); }, this);
    tools.build(u"place_part"_s, [this] {
        if (openForTool())
            m_host.library.openShelf(u"components"_s);
    }, [this, toSelect] {
        delete m_dialog;
        if (m_page)
            m_page->paper().giveUp();
        toSelect();
    }, this);
    tools.build(u"route"_s, [this] {
        if (!openForTool())
            return;
        auto &paper = m_page->paper();
        paper.setTool(isProto() ? BoardPaper::Tool::Wire : BoardPaper::Tool::Route);
        m_panel->setRouting(!isProto());
        paper.setFocus();
    }, [this, toSelect] {
        delete m_dialog;
        toSelect();
        if (m_panel)
            m_panel->setRouting(false);
    }, this);
    tools.build(u"design_check"_s, [this] {
        if (!isShown() && hasModules()) { // the electronics in the view, where no board is open
            emit modulesWanted();
            return;
        }
        if (!openForTool(true))
            return;
        m_host.tools.endActive(); // it answers at once, and Select goes on
        check();
    }, [this] { delete m_dialog; }, this);
    connect(&tools, &ToolRegister::activeChanged, this, [this] {
        const auto &active = m_host.tools.active();
        if (!active.isEmpty() && !isBoardTool(active) && !isUnderMap())
            close();
        else if (isShown())
            showSides();
        tellStatus();
        announce();
    });
}

// trace: DLG-ELEC-01.I2
void BoardMode::ask(const QString &why, bool isLink) {
    m_host.showModel();
    delete m_dialog;
    m_dialog = new AddBoardDialog(why, m_host.viewport.window());
    m_dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(m_dialog, &QDialog::accepted, this, [this] {
        const auto proto = m_dialog->protoBoard();
        const auto ready = m_dialog->boardTemplate();
        const bool isMeasured = m_dialog->isReferenceWanted();
        m_dialog = nullptr;
        if (isMeasured) {
            m_host.tools.start(u"reference_board"_s);
            return;
        }
        if (!proto.isEmpty()) {
            makeReady(u"add_layout"_s, proto);
            return;
        }
        if (!ready.isEmpty()) {
            makeReady(u"insert_board_template"_s, {{u"template"_s, ready}});
            return;
        }
        m_skipsDialog = true;
        if (m_host.tools.active() == "board"_L1) { // else the tool that needed a board gives way to the one that makes it
            m_skipsDialog = false;
            beginNew();
        } else {
            m_host.tools.start(u"board"_s);
        }
    });
    connect(m_dialog, &AddBoardDialog::fileWanted, this, &BoardMode::pickLink);
    connect(m_dialog, &QDialog::rejected, this, [this] {
        m_links->stopLinking();
        m_dialog = nullptr;
        m_host.tools.endActive();
    });
    m_dialog->open();
    if (isLink) {
        m_dialog->chooseKicad();
        pickLink();
    }
}

// trace: R-ELEC-008.C9, SCR-ELEC-02.S1
void BoardMode::beginNew() {
    dropSearch();
    m_isNew = true;
    m_soon.stop();
    m_reader.cancel();
    m_checker.cancel();
    m_caseReader.cancel();
    m_asksHeights = false;
    m_board = {};
    auto &paper = m_page->paper();
    paper.select({});
    paper.setBoard({});
    paper.setFindings({});
    m_main = CircuitView::Board;
    m_beside.reset();
    m_page->showKind(false, tr("Circuit board"));
    m_page->showBoards({}, {});
    m_page->say({});
    m_panel->beginNew(sketches());
    showPage();
    paper.setTool(BoardPaper::Tool::Outline);
    const auto size = m_panel->newBoard();
    paper.setNewOutline(size[u"width"].toDouble(), size[u"height"].toDouble(), size[u"corner"].toDouble());
    paper.fit();
    paper.setFocus();
}

void BoardMode::make() {
    const auto size = m_panel->newBoard();
    if (size.isEmpty())
        return;
    auto args = size;
    args[u"type"_s] = u"milled"_s;
    if (!m_host.project.execute(commandText(u"add_layout"_s, args, newId()))) {
        m_page->say(board_words::withoutCode(m_host.project.problem()));
        return;
    }
    const auto all = boards();
    m_layout = all.isEmpty() ? QString() : all.last().first;
    m_checks = false;
    m_host.tools.endActive();
}

/** Makes a board with holes, or one with its parts and traces, and shows it; the tool that needed a board goes on. */
// trace: DLG-ELEC-01.I3, R-ELEC-013.C3
void BoardMode::makeReady(const QString &type, const QJsonObject &args) {
    const auto tool = m_host.tools.active();
    m_host.tools.endActive();
    if (!m_host.project.execute(commandText(type, args, newId()))) {
        m_page->say(board_words::withoutCode(m_host.project.problem()));
        return;
    }
    if (const auto all = boards(); !all.isEmpty())
        open(all.last().first);
    if (tool == "place_part"_L1 || tool == "route"_L1 || (tool == "place_from_case"_L1 && !isProto()))
        m_host.tools.start(tool);
}

/** The new board is made or given up: shows the board there is, or none. */
void BoardMode::endNew() {
    delete m_dialog;
    if (!m_isNew)
        return;
    m_isNew = false;
    if (!m_page)
        return;
    m_page->paper().setTool(BoardPaper::Tool::Select);
    m_page->paper().setNewOutline(0, 0, 0);
    if (m_layout.isEmpty())
        close();
    else
        open(m_layout);
}

/** Shows the board that a tool works on; without one it asks how to make it. Boards with holes have no copper to check. */
bool BoardMode::openForTool(bool needsCopper) {
    if (isBoardInView() && !(needsCopper && isProto()))
        return true;
    if (needsCopper && isBoardInView()) {
        const auto milled = boards(true);
        const auto tool = m_host.tools.active();
        m_host.tools.endActive();
        QList<BoardFix> fixes;
        if (!milled.isEmpty())
            fixes = {{tr("Open %1").arg(milled.last().second), [this, tool, layout = milled.last().first] {
                          open(layout);
                          m_host.tools.start(tool);
                      }}};
        m_page->say(tool == "place_from_case"_L1 ? tr("Parts take their place from the case on boards that are milled. On this board they stand in its holes.")
                                                 : tr("The design check is for boards that are milled. The holes of this board join its parts."),
                    fixes);
        return false;
    }
    const bool changes = !needsCopper || m_host.tools.active() == "place_from_case"_L1; // which a linked board cannot be
    const auto all = changes ? ownBoards(needsCopper) : boards(true);
    if (all.isEmpty()) {
        ask(tr("Parts go on a board. Pick how you want to make the board."));
        return false;
    }
    const bool isKnown = std::ranges::any_of(all, [this](const auto &one) { return one.first == m_layout; });
    open(isKnown ? m_layout : all.last().first);
    return true;
}

QList<QPair<QString, QString>> BoardMode::boards(bool onlyMilled) const {
    QList<QPair<QString, QString>> all;
    QHash<QString, int> count;
    const auto layouts = answerOf(m_host.project, u"netlist"_s, {})[u"layouts"].toArray();
    for (const auto &one : layouts) {
        const auto type = one[u"type"].toString();
        static const QRegularExpression unnamed(u"^Board( \\d+)?$"_s); // as a new board is called, which the kind says better
        const auto part = one[u"part"].toString();
        auto name = type.startsWith("breadboard"_L1) ? tr("Breadboard layout")
                    : part.isEmpty() || unnamed.match(part).hasMatch() ? board_words::typeText(type) : part;
        if (const int number = ++count[name]; number > 1)
            name = tr("%1 %2").arg(name).arg(number);
        if (!onlyMilled || type == "milled"_L1)
            all.append({one[u"id"].toString(), name});
    }
    return all;
}

QList<QPair<QString, QString>> BoardMode::ownBoards(bool onlyMilled) const {
    auto all = boards(onlyMilled);
    all.removeIf([this](const auto &one) { return m_links->find(one.first); });
    return all;
}

QList<QPair<QString, QString>> BoardMode::sketches() const {
    QList<QPair<QString, QString>> all;
    for (const auto &part : m_host.project.parts())
        for (const auto &feature : part.features)
            if (feature.type == "sketch"_L1)
                all.append({feature.id, feature.name});
    return all;
}

// The page --------------------------------------------------------------------------------------------------------------------------

void BoardMode::joinPage() {
    auto &paper = m_page->paper();
    connect(&paper, &BoardPaper::commandWanted, this, &BoardMode::drawn);
    connect(&paper, &BoardPaper::previewWanted, this, &BoardMode::askPreview);
    connect(&paper, &BoardPaper::selectedChanged, this, [this] {
        if (!m_isNew && isShown()) {
            showPanel();
            if (m_page->paper().tool() == BoardPaper::Tool::Opening)
                readCase(); // the openings on its side of the board
            if (!m_isMarking && !isLinked()) // its parts are not those of the circuit
                setMark(m_page->paper().markOfSelected());
        }
        announce();
    });
    connect(&paper, &BoardPaper::busyChanged, this, [this] {
        if (!m_page->paper().isBusy()) {
            m_next.reset();
            m_trace.cancel();
            m_spot.cancel();
            m_legs.cancel();
            m_spoken.clear();
            if (!m_isNew)
                m_panel->showHeld({});
            if (std::exchange(m_hasPreviewWords, false))
                m_page->say({});
        }
        announce();
    });
    connect(&paper, &BoardPaper::outlineDragged, this, [this, &paper](double width, double height) {
        m_panel->setDragged(width, height);
        const auto size = m_panel->newBoard();
        paper.setNewOutline(size[u"width"].toDouble(width), size[u"height"].toDouble(height), size[u"corner"].toDouble());
    });
    connect(&paper, &BoardPaper::sizeTyped, m_panel, &BoardPanel::typeWidth);
    connect(&paper, &BoardPaper::told, this, [this](const QString &words) { m_page->say(words); });
    connect(&paper, &BoardPaper::menuWanted, this, &BoardMode::showMenu);
    connect(m_page, &BoardPage::solidWanted, this, &BoardMode::showSolid);
    connect(m_page, &BoardPage::promoteWanted, this, &BoardMode::askPromote);
    connect(m_page, &BoardPage::topMissing, this, [this] {
        if (!m_isNew)
            m_page->say(tr("This board has copper on the bottom only."), isLinked() ? QList<BoardFix>() : QList<BoardFix>{twoLayers()});
    });
    connect(m_page, &BoardPage::boardChosen, this, &BoardMode::open);
    connect(m_page, &BoardPage::carried, this, [this](const LibraryInsertion &insertion) {
        if (isLinked())
            tellReadOnly();
        else if (!m_isNew)
            hold({{u"library"_s, insertion.part}});
    });
}

void BoardMode::joinPanel() {
    connect(m_panel, &BoardPanel::commandWanted, this, &BoardMode::change);
    connect(m_panel, &BoardPanel::newSizeChanged, this, [this] {
        const auto size = m_panel->newBoard();
        m_page->paper().setNewOutline(size[u"width"].toDouble(), size[u"height"].toDouble(), size[u"corner"].toDouble());
    });
    connect(m_panel, &BoardPanel::okWanted, this, [this] {
        if (m_isNew)
            make();
    });
    connect(m_panel, &BoardPanel::linkWanted, this, [this] { ask({}, true); });
    connect(m_panel, &BoardPanel::cancelWanted, &m_host.tools, &ToolRegister::endActive);
    connect(m_panel, &BoardPanel::checkWanted, this, &BoardMode::check);
    connect(m_panel, &BoardPanel::rowChosen, this, &BoardMode::openFinding);
    connect(m_panel, &BoardPanel::placeWanted, this, [this](const QString &part) { hold({{u"part"_s, part}}); });
    connect(m_panel, &BoardPanel::holeWanted, this, [this] {
        m_host.tools.endActive();
        m_page->paper().setTool(BoardPaper::Tool::Hole);
        announce();
    });
    connect(m_panel, &BoardPanel::areaWanted, this, [this] {
        m_host.tools.endActive();
        m_page->paper().setTool(BoardPaper::Tool::KeepOut);
        announce();
    });
    connect(m_panel, &BoardPanel::viaWanted, this, [this] { m_page->paper().dropVia(); });
    connect(m_panel, &BoardPanel::routeWidthChanged, this, [this] { m_page->paper().setTraceWidth(m_panel->routeWidth()); });
}

void BoardMode::showPage() {
    m_host.showModel();
    placeViews();
    m_page->showPage(true);
    holdLinked(); // once it is shown
    m_panel->showOnlyHeights(false);
    showSides();
    m_opened = m_host.openProperties(true) || m_opened;
    tellStatus();
    announce();
}

void BoardMode::open(const QString &layout) {
    if (m_isNew)
        return;
    const bool isOther = layout != m_layout || !isShown();
    if (layout != m_layout) {
        dropSearch();
        m_checks = false;
        m_panel->showCheck({});
        m_page->paper().setFindings({});
    }
    m_layout = layout;
    m_asksHeights = false;
    m_panel->setAsksHeights(false);
    const QScopedValueRollback marking(m_isMarking, true); // what is lit stays so on the other board
    if (isOther) {
        m_page->paper().giveUp();
        m_page->paper().select({});
    }
    m_page->say({});
    readNow();
    if (m_board.isEmpty())
        return;
    if (const auto view = viewOf(layout)) {
        m_last.insert(*view, layout);
        if (!isInView(*view)) {
            m_main = *view;
            m_beside.reset();
        }
    }
    if (isLinked())
        m_page->paper().setTool(BoardPaper::Tool::Select);
    m_page->showKind(isProto(), kindName());
    m_page->showBoards(boards(), layout);
    showPage();
    readCase(); // which only a board in view has around it
    applyMark();
    m_page->paper().fit();
    m_page->paper().setFocus();
}

void BoardMode::close() {
    dropSearch();
    if (m_isNew) {
        m_isNew = false;
        m_page->paper().setNewOutline(0, 0, 0);
    }
    if (!isShown() && !m_asksHeights)
        return;
    m_asksHeights = false;
    m_soon.stop();
    m_reader.cancel();
    m_protoReader.cancel();
    m_checker.cancel();
    m_caseReader.cancel();
    m_drawer.cancel();
    m_lookedReader.cancel();
    m_lookedProtoReader.cancel();
    m_page->paper().setTool(BoardPaper::Tool::Select);
    m_page->showPage(false);
    m_host.tools.holdOne(u"route"_s, {});
    holdLinked();
    setMark({});
    m_panel->hide();
    showSides();
    if (std::exchange(m_opened, false))
        m_host.openProperties(false);
    if (isBoardTool(m_host.tools.active()))
        m_host.tools.endActive();
    tellStatus();
    announce();
}

// trace: R-ELEC-011.C6, SCR-ELEC-02.S8
void BoardMode::showSolid() {
    const auto parts = m_board[u"parts"].toArray();
    const bool asks = isBoardInView() && !isProto() && !isLinked() && std::ranges::any_of(parts, [](const auto &one) { return one[u"height"].isNull(); });
    close();
    m_asksHeights = asks;
    m_panel->setAsksHeights(asks);
    m_panel->showOnlyHeights(true);
    m_panel->setVisible(asks);
    if (asks)
        m_opened = m_host.openProperties(true);
    m_host.viewport.setFocus();
    announce();
}

void BoardMode::projectStarted() {
    close();
    m_layout.clear();
    m_board = {};
    m_last.clear();
    m_looked.clear();
    m_checks = false;
    m_lostOpenings.clear();
    m_panel->showCheck({});
}

// What the core says ----------------------------------------------------------------------------------------------------------------

void BoardMode::read() {
    if (m_isNew)
        return;
    leaveLostBoard();
    if (isShown())
        placeViews();
    if (!m_layout.isEmpty())
        (isProto() ? m_protoReader : m_reader).read({{u"layout"_s, m_layout}});
}

/** Reads the board without waiting for its turn, for what goes on with it at once. */
void BoardMode::readNow() {
    const auto milled = boards(true);
    const bool isMilled = std::ranges::any_of(milled, [this](const auto &one) { return one.first == m_layout; });
    takeBoard(answerOf(m_host.project, isMilled ? u"board"_s : u"proto_board"_s, {{u"layout"_s, m_layout}}));
}

void BoardMode::takeBoard(const QJsonObject &board) {
    if (m_isNew || board.isEmpty())
        return;
    if (!board.contains(u"width"_s)) { // it was undone or deleted
        close();
        m_layout.clear();
        m_board = {};
        return;
    }
    m_board = board;
    m_page->paper().setBoard(board);
    showPanel();
    tellStatus();
    if (const auto problem = board[u"problem"].toString(); !problem.isEmpty() && isBoardInView())
        m_page->say(board_words::withoutCode(problem));
    if (m_checks)
        m_checker.read({{u"layout"_s, m_layout}});
    if (m_asksHeights) {
        const auto parts = board[u"parts"].toArray();
        if (std::ranges::none_of(parts, [](const auto &one) { return one[u"height"].isNull(); }))
            close();
    }
    m_page->showReferences(sketches());
    readCase();
    m_keeping->look(); // the paper is no longer busy with what was let go
    emit boardRead();
}

void BoardMode::showPanel() {
    if (const auto *link = isLinked() ? m_links->find(m_layout) : nullptr)
        m_linkedPanel->showBoard(m_board, *link);
    else if (!isLinked())
        m_panel->showBoard(m_board, m_page->paper().selected(), sketches());
    showSides();
}

// trace: R-ELEC-010.C7
void BoardMode::check() {
    if (m_layout.isEmpty())
        return;
    if (isLinked()) {
        m_page->say(tr("KiCad checks the copper of this board. Run its design rules checker there."));
        return;
    }
    m_checks = true;
    m_revealsCheck = true;
    m_checker.read({{u"layout"_s, m_layout}});
}

void BoardMode::takeCheck(const QJsonObject &check) {
    if (check.isEmpty() || m_isNew)
        return;
    m_panel->showCheck(check, hasModules());
    if (std::exchange(m_revealsCheck, false))
        m_panel->revealCheck();
    m_page->paper().setFindings(check[u"errors"].toArray());
}

/** Tells the model tree which boards there are (DLG-ELEC-01 I3). */
void BoardMode::followProject() {
    m_circuit = answerOf(m_host.project, u"netlist"_s, {});
    showInTree();
    setMark(m_mark); // of which a part or the net can be gone
}

void BoardMode::showInTree() {
    const auto &netlist = m_circuit;
    QList<ModelTree::Board> rows;
    QHash<QString, QJsonObject> rowsOf;
    const auto layouts = netlist[u"layouts"].toArray();
    for (const auto &one : layouts)
        rowsOf.insert(one[u"id"].toString(), one.toObject());
    const auto all = boards();
    for (const auto &[id, name] : all) {
        const auto row = rowsOf.value(id);
        const auto jumpers = row[u"jumpers"].toVariant().toStringList();
        rows.append({.id = id, .name = name, .wires = row[u"wires"].toInt(), .linked = linkedTip(*m_links, id), .jumpers = jumpers, .isMilled = row[u"type"].toString() == "milled"_L1});
    }
    QStringList parts;
    const auto listed = netlist[u"parts"].toArray();
    for (const auto &part : listed)
        parts << part[u"designator"].toString();
    QList<ModelTree::Cable> cables;
    const auto allCables = netlist[u"cables"].toArray();
    for (const auto &cable : allCables)
        cables.append({.name = cable[u"name"].toString(), .isInChain = cable[u"way"].toString() == "chain"_L1});
    m_host.tree.showBoards(rows, parts, cables, tr("%1 parts, %2 nets").arg(parts.size()).arg(netlist[u"nets"].toArray().size()));
}

// What the window shows -------------------------------------------------------------------------------------------------------------

std::optional<QString> BoardMode::hint() const {
    if (m_asksHeights && m_host.tools.active().isEmpty())
        return tr("Type the heights that are missing, or go on without them");
    if (!isShown() || isUnderMap())
        return {};
    const auto &paper = m_page->paper();
    if (m_isNew)
        return tr("Drag a rectangle from the centre, or type the size");
    if (const auto words = drawingHint(); !words.isEmpty())
        return words;
    if (isProto()) {
        if (const auto link = linkHint(); !link.isEmpty())
            return link;
        if (paper.isBusy())
            return tr("The rings show the holes that the legs go into · Click puts the part down · R turns it");
        if (m_board[u"parts"].toArray().isEmpty())
            return tr("Drag a part from the Parts shelf onto the holes");
        return tr("Point at a hole to see what it is joined to. Drag a part to move it, or one of its legs to stretch it");
    }
    if (isLinked())
        return tr("Click a part, a trace or a hole to light it up. Drag the paper with the right button to move it, turn the wheel to zoom");
    if (paper.isHolding())
        return tr("Click to put the part down · R turns it · F puts it on the other side");
    if (paper.isRouting())
        return tr("Click for a bend, click a pad to finish · Backspace takes a bend back · V goes on on the other side");
    switch (paper.tool()) {
    case BoardPaper::Tool::Route:
        return tr("Click a pad to start a trace. The dashed lines show what is still to be joined");
    case BoardPaper::Tool::Hole:
        return tr("Click where the mounting hole goes");
    case BoardPaper::Tool::KeepOut:
        return tr("Drag an area that stays free of traces, vias and pads");
    case BoardPaper::Tool::Opening:
        return paper.selected().isEmpty() ? tr("Click the part that takes its place from the case") : tr("Click an opening that lights up, or pick one with the arrow keys and Enter");
    default:
        break;
    }
    if (m_host.tools.active() == "place_part"_L1)
        return tr("Drag a part from the library onto the board, or click one that is not on the board yet");
    return tr("Drag parts and traces to move them. Right-click for more");
}

QString BoardMode::kindName() const {
    return isProto() ? board_words::typeText(m_board[u"type"].toString()) : tr("Circuit board");
}

std::optional<QString> BoardMode::name() const {
    if ((!isShown() && !m_asksHeights) || isUnderMap())
        return {};
    return isBoardInView() || m_isNew || m_asksHeights ? kindName() : CircuitViews::nameOf(m_main);
}

std::optional<QString> BoardMode::properties() const {
    if ((!isShown() && !m_asksHeights) || isUnderMap())
        return {};
    return QString();
}

bool BoardMode::wantsEscape() const {
    if (!isShown() || !m_host.tools.active().isEmpty())
        return false;
    const auto &paper = m_page->paper();
    return m_assisted || m_plansFor || m_tidies || m_page->views().schematic().isMoving() || paper.isBusy() || paper.tool() != BoardPaper::Tool::Select || !paper.selected().isEmpty() || !m_mark.isEmpty();
}

void BoardMode::escape() {
    auto &paper = m_page->paper();
    if (m_assisted)
        stopAssist();
    else if (m_plansFor || m_tidies)
        stopPlan();
    else if (m_page->views().schematic().isMoving())
        m_page->views().schematic().giveUp();
    else if (paper.isBusy())
        paper.giveUp();
    else if (paper.tool() != BoardPaper::Tool::Select)
        paper.setTool(BoardPaper::Tool::Select);
    else {
        paper.select({});
        setMark({});
    }
    announce();
}
