/**
 * @file
 * The tools Add board, Place part, Route and Design check: a circuit board that is drawn in the app (SCR-ELEC-02, R-ELEC-008 to R-ELEC-011).
 */
#pragma once

#include "apart_reader.h"
#include "board_page.h"
#include "board_panel.h"
#include "circuit_mark.h"
#include "linked_banner.h"
#include "linked_boards.h"
#include "linked_panel.h"
#include "status_block.h"
#include "workspace_mode.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPair>
#include <QPointer>
#include <QString>
#include <QTimer>

#include <functional>
#include <optional>

class AddBoardDialog;
class CaseKeeping;
class CircuitPanel;
class PromoteDialog;
class QMenu;
class QPoint;
class QPointF;

/**
 * Shows the board over the 3D view and its settings in the properties. The page stays while the four tools of a board are used, and
 * goes away for every other tool. It changes the board with commands alone, and reads it again after each change.
 */
class BoardMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Joins the list of the host and makes the four tools work. */
    explicit BoardMode(const ModeHost &host);
    ~BoardMode() override;

    BoardPage &page() const { return *m_page; }
    BoardPanel &panel() const { return *m_panel; }
    /** The dialog Add board, while it is open. */
    AddBoardDialog *dialog() const;
    bool isShown() const;
    /** The board that is shown; empty while a new one is drawn. */
    const QString &layout() const { return m_layout; }
    /** Whether the status block counts the connections of the open board, so that nobody else has to. */
    bool countsConnections() const { return !openConnections().isEmpty(); }
    /** The boards that are linked from KiCad, and how their files stand. */
    LinkedBoards &links() const { return *m_links; }
    LinkedPanel &linkedPanel() const { return *m_linkedPanel; }
    LinkedBanner &banner() const { return *m_banner; }
    /** Asks for the file of a link in this way instead of with the file dialog, for tests. */
    void setAskFile(std::function<QString()> ask) { m_askFile = std::move(ask); }
    /** The `drill` and `size` of the pads of a new jumper, in mm, as the machine for circuit boards has them; empty for the usual ones. */
    void setJumperPads(const QJsonObject &pads);
    /** Whether an answer of the core is awaited. */
    bool isReading() const;

    /** What of the circuit is lit in every view and in the model tree (UXR-ELEC-001 C1). */
    const CircuitMark &mark() const { return m_mark; }

    std::optional<QString> hint() const override;
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    QWidget *overView() const override { return m_page; }
    bool wantsEscape() const override;
    void escape() override;
    void projectStarted() override;
    void workspaceLeft() override { close(); }

    /** Shows this board, as if somebody had opened it from the model tree. */
    void open(const QString &layout);
    /** Runs the design check of the open board and shows what it found. */
    void check();

signals:
    /** The open board was read again, as after a change. */
    void boardRead();
    /** The design check was wanted where no board is open, for what is in the view: modules, stops, batteries and cables (R-ELEC-023 C7, R-ELEC-035 C6). */
    void modulesWanted();
    /** The dialog Promote opens: who knows the machines and the bits gives them to it. */
    void promoting(PromoteDialog &dialog);

private:
    static bool isBoardTool(const QString &tool);
    bool hasModules() const;
    /** What the page draws next, and with which arguments. */
    struct Question {
        QString view;
        QJsonObject args;
    };

    /** Whether the pin map is open, which keeps the board in sight and takes the place of its panel. */
    bool isUnderMap() const;
    void buildTools();
    void joinPage();
    void joinPanel();
    void ask(const QString &why, bool isLink = false);
    void askPromote(const QString &type);
    void beginNew();
    void make();
    void makeReady(const QString &type, const QJsonObject &args);
    void endNew();
    bool openForTool(bool needsCopper = false);
    void showPage();
    void close();
    void showSolid();
    void read();
    void takeBoard(const QJsonObject &board);
    void showPanel();
    void takeCheck(const QJsonObject &check);
    void openFinding(const QJsonObject &row);
    QList<BoardFix> fixesOf(const QJsonObject &finding);
    BoardFix twoLayers();
    void askPreview(const QString &view, const QJsonObject &args);
    void startPreview(const Question &question);
    void takePreview(const QJsonObject &answer);
    void sayPreview(const QJsonObject &answer);
    bool execute(const QString &type, QJsonObject args);
    void change(const QString &type, const QJsonObject &args);
    void drawn(const QString &type, const QJsonObject &args);
    void tellRefusal(const QString &type, const QJsonObject &args);
    void reroute(const QJsonObject &what);
    void showMenu(const QString &id, const QPoint &at, const QPointF &place);
    void hold(const QJsonObject &what);
    /** The boards of the project, as ID and name; only those to mill, or all. */
    QList<QPair<QString, QString>> boards(bool onlyMilled = false) const;
    /** The boards that a tool can change: all but those that are linked from KiCad. */
    QList<QPair<QString, QString>> ownBoards(bool onlyMilled = false) const;
    bool isProto() const { return m_board.contains(u"joined"); }
    bool isLinked() const { return m_board.contains(u"link"); }
    /** What kind of board is open: "Perfboard". */
    QString kindName() const;
    void readNow();

    // Route assist, in board_mode_assist.cpp
    void joinAssist();
    void assist(const QString &net);
    void takeRoutes(const QJsonObject &answer);
    void tellNoWay(const QString &net, const QJsonObject &open);
    void stopAssist();
    std::optional<QString> dropSearch();
    /** What a net is called; empty when the circuit no longer has it. */
    QString nameOfNet(const QString &net) const;
    /** Whether a connection of the net is open whose two parts are on the board. */
    bool hasOpenConnection(const QString &net) const;
    BoardFix assistFix(const QString &net);
    bool beginSearch(const QString &net);

    // Jumpers, in board_mode_jumpers.cpp
    void joinJumpers();
    QJsonObject jumperEnds() const;
    void jumpSelected();
    void seekJumper(const QJsonObject &ends, const QString &net);
    bool endSearch(const QJsonObject &answer, const std::function<void()> &again);
    void takeJumper(const QJsonObject &answer);
    void showNewJumper();
    void traceInstead(const QString &jumper);
    void takeTrace(const QJsonObject &answer);
    void swapJumper(const QString &jumper, const QString &part);
    void addJumperActions(QMenu &menu, const QString &id, const QPointF &place);

    // The case around the board and the parts that take their place from it, in board_mode_case.cpp
    void joinCase();
    void readCase();
    void takeCase(const QJsonObject &answer);
    void tellOpenings();
    void tellLostOpenings();
    void placeFromCase(const QString &part, const QJsonValue &opening);
    void reverseDrive(const QString &part, const QJsonValue &opening);
    /** Starts to pick an opening for a part. */
    void pickOpening(const QString &part);
    /** Whether a part is tied to an opening; with `follows` only when it takes its place from it. */
    bool isTied(const QString &part, bool follows) const;
    BoardFix letGoFix(const QString &part);

    // Wires, bridges and cuts, in board_mode_wires.cpp
    void joinWires();
    void useLinkTool(BoardPaper::Tool tool);
    QList<StatusBlock::Count> openConnections() const;
    void tellStatus();
    void offerRemoval(const QJsonObject &wire);
    void tellNewConnection(const QJsonArray &before);
    QString linkHint() const;
    void showProtoMenu(const QString &id, const QPoint &at, const QPointF &place);
    void followProject();

    // Boards that are linked from KiCad, in board_mode_linked.cpp
    void joinLinks();
    bool holdsReload() const;
    QString askKicadFile() const;
    void pickLink();
    void locate(const QString &layout);
    void showLinks();
    void showInTree();
    void holdLinked();
    void tellReadOnly();
    void askCopy();
    void makeCopy();
    void showChanges(const QString &layout);

    // A breadboard from the circuit, and what the schematic changes of itself, in board_mode_breadboard.cpp
    void joinBreadboard();
    void showBreadboardButtons();
    void askBreadboard();
    /** Works out a breadboard: a new one, or with a layout that one again. */
    void planBreadboard(const QString &layout);
    bool dropPlan();
    void stopPlan();
    void takePlan(const QJsonObject &plan);
    void readMissing();
    /** A command that is of the circuit and of no board; a refusal is said over the view. */
    bool changeCircuit(const QString &type, const QJsonObject &args);
    void askTidy();
    void takeTidy(const QJsonObject &drawing);
    void markSelected();
    /** What kind of board a layout is; empty when there is none. */
    QString typeOf(const QString &layout) const;

    // The views of the circuit, in board_mode_views.cpp
    void joinViews();
    void setViews(CircuitView main, std::optional<CircuitView> beside);
    void placeViews();
    void readViews();
    void takeDrawing(const QJsonObject &drawing);
    void takeLooked(const QJsonObject &board);
    void leaveLostBoard();
    void showSides();
    bool isBoardInView() const;
    bool isInView(CircuitView view) const { return m_main == view || m_beside == view; }
    /** The view that a board belongs to; none when it is no longer in the project. */
    std::optional<CircuitView> viewOf(const QString &layout) const;
    /** The board of this kind that was used last. */
    QString lastOf(CircuitView view) const;
    void setMark(CircuitMark mark);
    void applyMark();
    QStringList partsOf(const CircuitMark &mark) const;
    QString drawingHint() const;
    /** Whether the circuit has parts. */
    bool hasParts() const { return !m_circuit[u"parts"].toArray().isEmpty(); }
    QList<QPair<QString, QString>> sketches() const;

    const ModeHost m_host;
    QPointer<BoardPage> m_page;
    QPointer<BoardPanel> m_panel;
    QPointer<AddBoardDialog> m_dialog;
    QPointer<PromoteDialog> m_promote;
    QPointer<CircuitPanel> m_circuitPanel;
    QPointer<LinkedPanel> m_linkedPanel;
    QPointer<LinkedBanner> m_banner;
    LinkedBoards *m_links;
    std::function<QString()> m_askFile;
    QJsonObject m_circuit; ///< The last answer about the netlist: what there is to light, and the boards.
    CircuitView m_main = CircuitView::Board; ///< The first view that is open.
    std::optional<CircuitView> m_beside;     ///< The view beside it.
    QHash<CircuitView, QString> m_last;      ///< The boards that were open last.
    QString m_looked;                        ///< The board beside the open one.
    CircuitMark m_mark;
    bool m_isMarking = false;  ///< The views are told what is lit: what they answer is no choice of the member.
    bool m_triedToEdit = false; ///< Somebody tried to change the circuit in the schematic, which cannot be.
    QTimer m_soon;     ///< Several changes in a row are read once.
    QString m_layout;
    QJsonObject m_board;
    bool m_isNew = false;         ///< The outline of a new board is drawn.
    bool m_skipsDialog = false;   ///< The dialog was answered for another tool.
    bool m_checks = false;        ///< The check was asked for, and follows every change from then on.
    bool m_revealsCheck = false; // somebody asked for the check: its result is scrolled into view
    bool m_asksHeights = false;   ///< Board to 3D was clicked, and parts have no height.
    bool m_opened = false;        ///< This opened the properties of a narrow window.
    bool m_hasPreviewWords = false;
    QString m_spoken; ///< What the preview said last about the holes.
    QTimer m_patience;                 ///< Until it says that route assist is still looking.
    std::optional<QString> m_assisted; ///< The net that route assist works on; empty for all.
    QJsonObject m_assistedBoard;       ///< The board as it was then.
    QJsonObject m_jumperPads, m_jumperEnds; ///< The pads of new jumpers, and what a jumper is looked for or is to become a trace.
    CaseKeeping *m_keeping = nullptr;
    QString m_lostOpenings; ///< The parts whose opening is gone, as they were named last.
    QTimer m_planPatience;               ///< Until it says that the parts are still being placed.
    std::optional<QString> m_plansFor;   ///< The breadboard that is drawn again; empty for a new one, none while nothing is worked out.
    bool m_tidies = false;               ///< The symbols are being put in order.
    std::optional<Question> m_next; ///< Asked while the last preview was still worked out.
    ApartReader m_reader, m_protoReader, m_checker, m_trace, m_spot, m_legs, m_drawer, m_lookedReader, m_lookedProtoReader, m_assist, m_jumperPlan, m_jumperTrace, m_caseReader, m_planner, m_missingReader, m_tidyReader; ///< Last, as they deliver to what is above.
};
