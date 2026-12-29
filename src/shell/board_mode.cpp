#include "board_mode.h"

#include "add_board_dialog.h"
#include "board_paper.h"
#include "board_words.h"
#include "circuit_export_mode.h"
#include "length_field.h"
#include "library_details.h"
#include "library_rail.h"
#include "model_tree.h"
#include "project.h"
#include "sketch_command.h"
#include "step_edit.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMenu>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int SOON = 60; ///< In ms.

bool isBoardTool(const QString &tool) { return tool == "board"_L1 || tool == "place_part"_L1 || tool == "route"_L1 || tool == "design_check"_L1; }

QJsonObject answerOf(const Project &project, const QString &view, const QJsonObject &args) {
    const auto text = project.isClosed() ? std::nullopt : project.query(view, QJsonDocument(args).toJson(QJsonDocument::Compact));
    return text ? QJsonDocument::fromJson(*text).object() : QJsonObject();
}

/** The part that an item of a finding belongs to: "U1" of "U1.D9"; empty for copper, holes and areas. */
QString partOf(const BoardPaper &paper, const QString &item) {
    const auto part = item.section(u'.', 0, 0);
    return paper.part(part).isEmpty() ? QString() : part;
}

} // namespace

BoardMode::BoardMode(const ModeHost &host)
    : m_host(host), m_page(new BoardPage(host.viewport, host.viewport.drawsIntoWindow())), m_panel(new BoardPanel(host.project)),
      m_reader(host.project, u"board"_s, [this](const QJsonObject &board) { takeBoard(board); }),
      m_protoReader(host.project, u"proto_board"_s, [this](const QJsonObject &board) { takeBoard(board); }),
      m_checker(host.project, u"board_check"_s, [this](const QJsonObject &check) { takeCheck(check); }),
      m_trace(host.project, u"trace_preview"_s, [this](const QJsonObject &answer) { takePreview(answer); }),
      m_spot(host.project, u"spot_preview"_s, [this](const QJsonObject &answer) { takePreview(answer); }),
      m_legs(host.project, u"hole_preview"_s, [this](const QJsonObject &answer) { takePreview(answer); }) {
    setParent(&host.owner);
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1); // above the free space
    m_panel->hide();
    m_soon.setSingleShot(true);
    m_soon.setInterval(SOON);
    connect(&m_soon, &QTimer::timeout, this, &BoardMode::read);
    const auto soon = [this] {
        if (!m_layout.isEmpty() && (isShown() || m_asksHeights))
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
    // The panels over the view close when the window becomes narrow or wide, also with larger letters: this one comes back.
    host.onNarrowChanged([this] { m_opened = (isShown() || m_asksHeights) && m_host.openProperties(true); });
    host.library.setTaker([this](const LibraryInsertion &insertion) {
        if (!isShown() || m_isNew)
            return false;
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
    delete m_page;
    delete m_panel;
}

AddBoardDialog *BoardMode::dialog() const { return m_dialog; }

bool BoardMode::isShown() const { return m_page && !m_page->isHidden(); }

bool BoardMode::isReading() const { return m_soon.isActive() || m_next || m_reader.isRunning() || m_protoReader.isRunning() || m_checker.isRunning() || m_trace.isRunning() || m_spot.isRunning() || m_legs.isRunning(); }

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
        if (!openForTool(true))
            return;
        m_page->paper().setTool(BoardPaper::Tool::Route);
        m_panel->setRouting(true);
    }, [this, toSelect] {
        delete m_dialog;
        toSelect();
        if (m_panel)
            m_panel->setRouting(false);
    }, this);
    tools.build(u"design_check"_s, [this] {
        if (!openForTool(true))
            return;
        m_host.tools.endActive(); // it answers at once, and Select goes on
        check();
    }, [this] { delete m_dialog; }, this);
    connect(&tools, &ToolRegister::activeChanged, this, [this] {
        const auto &active = m_host.tools.active();
        if (!active.isEmpty() && !isBoardTool(active))
            close();
        announce();
    });
}

// trace: DLG-ELEC-01.I2
void BoardMode::ask(const QString &why) {
    m_host.showModel();
    delete m_dialog;
    m_dialog = new AddBoardDialog(why, m_host.viewport.window());
    m_dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(m_dialog, &QDialog::accepted, this, [this] {
        const auto proto = m_dialog->protoBoard();
        m_dialog = nullptr;
        if (!proto.isEmpty()) {
            makeProto(proto);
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
    connect(m_dialog, &QDialog::rejected, this, [this] {
        m_dialog = nullptr;
        m_host.tools.endActive();
    });
    m_dialog->open();
}

// trace: R-ELEC-008.C9, SCR-ELEC-02.S1
void BoardMode::beginNew() {
    m_isNew = true;
    m_soon.stop();
    m_reader.cancel();
    m_checker.cancel();
    m_asksHeights = false;
    m_board = {};
    auto &paper = m_page->paper();
    paper.select({});
    paper.setBoard({});
    paper.setFindings({});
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

/** Makes a board with holes and shows it; the tool that needed a board goes on. */
// trace: DLG-ELEC-01.I3
void BoardMode::makeProto(const QJsonObject &args) {
    const auto tool = m_host.tools.active();
    m_host.tools.endActive();
    if (!m_host.project.execute(commandText(u"add_layout"_s, args, newId()))) {
        m_page->say(board_words::withoutCode(m_host.project.problem()));
        return;
    }
    if (const auto all = boards(); !all.isEmpty())
        open(all.last().first);
    if (tool == "place_part"_L1)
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

/** Shows the board that a tool works on; without one it asks how to make it. Boards with holes have no traces to route or check. */
bool BoardMode::openForTool(bool needsCopper) {
    if (isShown() && !m_layout.isEmpty() && !(needsCopper && isProto()))
        return true;
    if (needsCopper && isShown() && !m_layout.isEmpty()) {
        const auto milled = boards(true);
        const auto tool = m_host.tools.active();
        m_host.tools.endActive();
        QList<BoardFix> fixes;
        if (!milled.isEmpty())
            fixes = {{tr("Open %1").arg(milled.last().second), [this, tool, layout = milled.last().first] {
                          open(layout);
                          m_host.tools.start(tool);
                      }}};
        m_page->say(tr("Traces and the design check are for boards that are milled. The holes of this board join its parts."), fixes);
        return false;
    }
    const auto all = boards(needsCopper);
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
        auto name = type.startsWith("breadboard"_L1) ? tr("Breadboard layout") : board_words::typeText(type);
        if (const int number = ++count[name]; number > 1)
            name = tr("%1 %2").arg(name).arg(number);
        if (!onlyMilled || type == "milled"_L1)
            all.append({one[u"id"].toString(), name});
    }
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
        if (!m_isNew && isShown())
            showPanel();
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
    connect(m_page, &BoardPage::topMissing, this, [this] {
        if (!m_isNew)
            m_page->say(tr("This board has copper on the bottom only."), {twoLayers()});
    });
    connect(m_page, &BoardPage::boardChosen, this, &BoardMode::open);
    connect(m_page, &BoardPage::carried, this, [this](const LibraryInsertion &insertion) {
        if (!m_isNew)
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
    m_page->showPage(true);
    m_panel->showOnlyHeights(false);
    m_panel->show();
    m_opened = m_host.openProperties(true) || m_opened;
    announce();
}

void BoardMode::open(const QString &layout) {
    if (m_isNew)
        return;
    const bool isOther = layout != m_layout || !isShown();
    if (layout != m_layout) {
        m_checks = false;
        m_panel->showCheck({});
        m_page->paper().setFindings({});
    }
    m_layout = layout;
    m_asksHeights = false;
    m_panel->setAsksHeights(false);
    if (isOther) {
        m_page->paper().giveUp();
        m_page->paper().select({});
    }
    m_page->say({});
    const auto milled = boards(true);
    const bool isMilled = std::ranges::any_of(milled, [&layout](const auto &one) { return one.first == layout; });
    takeBoard(answerOf(m_host.project, isMilled ? u"board"_s : u"proto_board"_s, {{u"layout"_s, layout}}));
    if (m_board.isEmpty())
        return;
    m_page->showKind(isProto(), kindName());
    m_page->showBoards(boards(), layout);
    showPage();
    m_page->paper().fit();
    m_page->paper().setFocus();
}

void BoardMode::close() {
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
    m_page->paper().setTool(BoardPaper::Tool::Select);
    m_page->showPage(false);
    m_panel->hide();
    if (std::exchange(m_opened, false))
        m_host.openProperties(false);
    if (isBoardTool(m_host.tools.active()))
        m_host.tools.endActive();
    announce();
}

// trace: R-ELEC-011.C6, SCR-ELEC-02.S8
void BoardMode::showSolid() {
    const auto parts = m_board[u"parts"].toArray();
    const bool asks = !isProto() && std::ranges::any_of(parts, [](const auto &one) { return one[u"height"].isNull(); });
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
    m_checks = false;
    m_panel->showCheck({});
}

// What the core says ----------------------------------------------------------------------------------------------------------------

void BoardMode::read() {
    if (m_isNew || m_layout.isEmpty())
        return;
    (isProto() ? m_protoReader : m_reader).read({{u"layout"_s, m_layout}});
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
    if (const auto problem = board[u"problem"].toString(); !problem.isEmpty())
        m_page->say(board_words::withoutCode(problem));
    if (m_checks)
        m_checker.read({{u"layout"_s, m_layout}});
    if (m_asksHeights) {
        const auto parts = board[u"parts"].toArray();
        if (std::ranges::none_of(parts, [](const auto &one) { return one[u"height"].isNull(); }))
            close();
    }
}

void BoardMode::showPanel() { m_panel->showBoard(m_board, m_page->paper().selected(), sketches()); }

// trace: R-ELEC-010.C7
void BoardMode::check() {
    if (m_layout.isEmpty())
        return;
    m_checks = true;
    m_revealsCheck = true;
    m_checker.read({{u"layout"_s, m_layout}});
}

void BoardMode::takeCheck(const QJsonObject &check) {
    if (check.isEmpty() || m_isNew)
        return;
    m_panel->showCheck(check);
    if (std::exchange(m_revealsCheck, false))
        m_panel->revealCheck();
    m_page->paper().setFindings(check[u"errors"].toArray());
}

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
    m_page->say(board_words::airwireText(row), {{tr("Route it"), [this] { m_host.tools.start(u"route"_s); }}});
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
            return {{tr("Re-route %1").arg(trace[u"shown"].toString()), [this, id = item.toString()] { reroute({{u"items"_s, QJsonArray{id}}}); }}};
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
    if (m_host.project.execute(commandText(type, args, newId()))) {
        m_page->say({});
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
    }
    m_page->say(board_words::withoutCode(problem), fixes);
}

// trace: SCR-ELEC-02.I6
void BoardMode::reroute(const QJsonObject &what) {
    change(u"delete_board_items"_s, what);
    m_host.tools.start(u"route"_s);
}

void BoardMode::hold(const QJsonObject &what) {
    if (m_host.tools.active() != "place_part"_L1)
        m_host.tools.endActive();
    auto &paper = m_page->paper();
    paper.setTool(BoardPaper::Tool::Select);
    m_page->say({});
    paper.hold(what);
    paper.setFocus();
}

/** Tells the model tree which boards there are (DLG-ELEC-01 I3). */
void BoardMode::followProject() {
    const auto netlist = answerOf(m_host.project, u"netlist"_s, {});
    QList<ModelTree::Board> rows;
    const auto all = boards();
    for (const auto &[id, name] : all)
        rows.append({.id = id, .name = name});
    m_host.tree.showBoards(rows, tr("%1 parts, %2 nets").arg(netlist[u"parts"].toArray().size()).arg(netlist[u"nets"].toArray().size()));
}

// trace: SCR-ELEC-01.E15
void BoardMode::showProtoMenu(const QString &id, const QPoint &at) {
    auto *menu = new QMenu(m_page);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName(u"boardMenu"_s);
    if (const auto part = m_page->paper().part(id); !part.isEmpty()) {
        const double to = std::fmod(part[u"rotation"].toDouble() + 90, 360);
        menu->addAction(tr("Turn 90°"), this, [this, id, to] { change(u"place_in_holes"_s, {{u"part"_s, id}, {u"rotation"_s, to}}); });
        menu->addAction(tr("Take off the board"), this, [this, id] { change(u"take_off_board"_s, {{u"part"_s, id}}); });
        menu->addSeparator();
    }
    if (auto *circuit = m_host.modes.find<CircuitExportMode>()) {
        const auto items = circuit->menuItems();
        for (const auto &item : items)
            menu->addAction(item.action);
    }
    menu->popup(at);
}

void BoardMode::showMenu(const QString &id, const QPoint &at, const QPointF &place) {
    if (isProto()) {
        showProtoMenu(id, at);
        return;
    }
    auto &paper = m_page->paper();
    auto *menu = new QMenu(m_page);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName(u"boardMenu"_s);
    const QJsonObject item{{u"items"_s, QJsonArray{id}}};
    const auto trace = paper.trace(id), copper = trace.isEmpty() ? paper.entry(u"vias", id) : trace;
    if (!copper.isEmpty()) {
        const auto net = copper[u"net"].toString();
        menu->addAction(tr("Delete and re-route %1").arg(copper[u"shown"].toString()), this, [this, net] { reroute({{u"net"_s, net}}); });
        const bool locked = copper[u"locked"].toBool();
        menu->addAction(locked ? tr("Unlock") : tr("Lock"), this,
                        [this, id, locked] { change(u"lock_traces"_s, {{u"traces"_s, QJsonArray{id}}, {u"locked"_s, !locked}}); });
        if (!trace.isEmpty())
            menu->addAction(tr("Add a via here"), this, [this, net, place] { change(u"add_via"_s, {{u"net"_s, net}, {u"x"_s, place.x()}, {u"y"_s, place.y()}}); });
    }
    if (paper.part(id).isEmpty())
        menu->addAction(tr("Delete"), this, [this, item] { change(u"delete_board_items"_s, item); });
    else
        menu->addAction(tr("Take off the board"), this, [this, id] { change(u"take_off_board"_s, {{u"part"_s, id}}); });
    menu->popup(at);
}

// What the window shows -------------------------------------------------------------------------------------------------------------

std::optional<QString> BoardMode::hint() const {
    if (m_asksHeights && m_host.tools.active().isEmpty())
        return tr("Type the heights that are missing, or go on without them");
    if (!isShown())
        return {};
    const auto &paper = m_page->paper();
    if (m_isNew)
        return tr("Drag a rectangle from the centre, or type the size");
    if (isProto()) {
        if (paper.isBusy())
            return tr("The rings show the holes that the legs go into · Click puts the part down · R turns it");
        if (m_board[u"parts"].toArray().isEmpty())
            return tr("Drag a part from the Parts shelf onto the holes");
        return tr("Point at a hole to see what it is joined to. Drag a part to move it, or one of its legs to stretch it");
    }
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
    if (!isShown() && !m_asksHeights)
        return {};
    return kindName();
}

std::optional<QString> BoardMode::properties() const {
    if (!isShown() && !m_asksHeights)
        return {};
    return QString();
}

bool BoardMode::wantsEscape() const {
    if (!isShown() || !m_host.tools.active().isEmpty())
        return false;
    const auto &paper = m_page->paper();
    return paper.isBusy() || paper.tool() != BoardPaper::Tool::Select || !paper.selected().isEmpty();
}

void BoardMode::escape() {
    auto &paper = m_page->paper();
    if (paper.isBusy())
        paper.giveUp();
    else if (paper.tool() != BoardPaper::Tool::Select)
        paper.setTool(BoardPaper::Tool::Select);
    else
        paper.select({});
    announce();
}
