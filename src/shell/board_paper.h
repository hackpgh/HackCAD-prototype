/**
 * @file
 * The circuit board as it is drawn (SCR-ELEC-02), and the board with holes (SCR-ELEC-01): seen from the top, in millimetres from its
 * centre.
 */
#pragma once

#include "circuit_mark.h"
#include "hole_sheet.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QPixmap>
#include <QPoint>
#include <QPointF>
#include <QPointer>
#include <QPolygonF>
#include <QSet>
#include <QString>
#include <QTransform>
#include <QWidget>

#include <optional>

class QToolButton;

/**
 * Draws what the view `board` or `proto_board` of the core gives and takes the pointer and the keys on it. It changes nothing itself: it asks for a
 * preview while something is dragged or drawn (previewWanted), and for a command when it is let go (commandWanted). Whoever holds it
 * answers with setPreview(), and after a command with setBoard() or refused().
 */
class BoardPaper : public QWidget {
    Q_OBJECT
public:
    /** What a click on the board does. */
    enum class Tool { Select, Outline, Route, Hole, KeepOut, Wire, Bridge, CutStrip, Opening };
    /** What can be shown and hidden (E4). */
    enum Layer { TopCopper, BottomCopper, Silkscreen, Drill, LAYERS };

    explicit BoardPaper(QWidget *parent = nullptr);

    /** Shows a board as the core gives it; what was dragged is where the board has it now. */
    void setBoard(const QJsonObject &board);
    const QJsonObject &board() const { return m_board; }
    /** Shows an answer to previewWanted(), an empty one when the core could not say; `latest` when it is that to the last question. */
    void setPreview(const QJsonObject &preview, bool latest = true);
    const QJsonObject &preview() const { return m_preview; }
    /** The core refused what was asked last: what was dragged goes back, a trace that is drawn stays. */
    void refused();
    /** What was drawn last is on the board: the trace ends, or goes on from its via on the other copper. */
    void accepted();

    /** What a click does from now on; gives up what is being drawn. */
    void setTool(Tool tool);
    Tool tool() const { return m_tool; }
    /** Holds a part at the pointer until a click puts it down: `part` of the circuit, or `library` for a new one; none with an empty object. */
    void hold(const QJsonObject &what);
    /** Whether a part is held. */
    bool isHolding() const { return !m_held.isEmpty(); }
    /** Moves the part that is held to a point of the widget, as while it is dragged in from the library. */
    void carryTo(const QPointF &at);
    /** Puts the part that is held down where it is. */
    void putDown();

    /** The selected part, trace, via, hole or area, by ID; empty when none is. */
    const QString &selected() const { return m_selected; }
    void select(const QString &id);
    /** Whether an ID is that of a part on the board. */
    QJsonObject part(const QString &id) const { return entry(u"parts", id); }
    /** A trace of the board, by ID; empty when it has none. */
    QJsonObject trace(const QString &id) const { return entry(u"traces", id); }
    /** A jumper of the board, by ID; empty when it has none. */
    QJsonObject jumper(const QString &id) const { return entry(u"jumpers", id); }
    /** An entry of a list of the board, by its ID or by its part; empty when it has none. */
    QJsonObject entry(QStringView list, const QString &id) const;

    /** Whether the top copper is the active one, on which traces are drawn; never on a board with one layer. */
    bool isTopActive() const { return m_isTopActive && copperLayers() == 2; }
    void setTopActive(bool top);
    int copperLayers() const { return m_board[u"copper"].toInt(1); }
    bool isShown(Layer layer) const { return !m_hidden.contains(layer); }
    void setShown(Layer layer, bool shown);

    /** The width of the traces that are drawn; 0 for that of the rules. */
    void setTraceWidth(double width) { m_traceWidth = width; }
    /** Marks these findings of the check on the board (A2). */
    void setFindings(const QJsonArray &findings);
    /** A place between two nets that the bit of the milling job is too wide for. */
    struct Gap {
        QPointF at;
        QString text; ///< How wide it is, and what the bit needs.
    };
    /** Marks these gaps on the board (SCR-ELEC-02 E18). */
    void setGaps(const QList<Gap> &gaps);
    const QList<Gap> &gaps() const { return m_gaps; }
    /** Brings a place into the middle, close enough to see it. */
    void showPlace(const QPointF &at);
    /** Shows the whole board. */
    void fit();
    /** The rectangle that is drawn before the board is made (S1); width 0 for none. */
    void setNewOutline(double width, double height, double corner);

    /** Whether something is dragged, drawn or held, which Esc gives up first. */
    bool isBusy() const;
    /** Gives up what is dragged, drawn or held. */
    void giveUp();
    /** Takes the last bend of the trace away that is drawn. */
    void takeBendBack();
    /** Ends the trace that is drawn where the pointer is with a via, and goes on on the other side (I4). */
    void dropVia();
    /** Finishes the trace that is drawn at the pointer; `connect` joins the pins of both ends in the circuit. */
    void finishTrace(bool connect);
    /** Whether a trace is being drawn. */
    bool isRouting() const { return !m_route.isEmpty(); }

    /** Whether the board has holes in a grid, for wires and legs, instead of copper to mill. */
    bool isProto() const { return !m_sheet.isEmpty(); }
    /** Whether the board is linked from KiCad, so that it is only looked at. */
    bool isLinked() const { return m_board.contains(u"link"); }
    const HoleSheet &sheet() const { return m_sheet; }
    /** The joined holes that are lit; -1 for none. */
    int litGroup() const;
    /** Whether the board is shown turned over, its left side on the right. */
    bool isUnderside() const { return m_isUnderside; }
    void setUnderside(bool underside);
    /** Whether the wires that are drawn from now on are flexible ones instead of flat jumpers. */
    void setFlexible(bool flexible) { m_isFlexible = flexible; }
    bool isFlexible() const { return m_isFlexible; }
    /** Whether a wire is being drawn. */
    bool isWiring() const { return !m_wire.isEmpty(); }
    /** What a wire is selected by. */
    static QString wireId(const QJsonObject &wire);
    /** A wire of the board, by that; empty when it has none. */
    QJsonObject wire(const QString &id) const;
    /** The connections that are not made yet, in their order (R-ELEC-007 C3). */
    QList<QJsonObject> unmade() const;
    /** The one to make next, while the Wire tool is on; empty when there is none. */
    QJsonObject nextConnection() const;
    /** Makes one of the unmade connections the next one, by its place in their order. */
    void setNext(int place);
    /** The unmade connection whose dashed line is at a point of the board; empty when none is. */
    QJsonObject connectionAt(const QPointF &at) const;
    /** The words at the pointer: why a part does not fit, or what is joined to the hole under it; empty when there are none. */
    QString note() const;
    /** The hole that the arrow keys went to last; empty before that. */
    const QString &cursorHole() const { return m_cursor; }

    /** Lights what is chosen in the circuit, in this view or another (UXR-ELEC-001). */
    void setMark(const CircuitMark &mark);
    /** What the selected thing is in the circuit; empty when it is nothing there. */
    CircuitMark markOfSelected() const;
    /** What a click on this point of the board chooses where nothing can be selected: a connection still to make, or the net of a hole. */
    CircuitMark markAt(const QPointF &at) const;
    /** The parts of this board that are lit. */
    QStringList litParts() const;
    /** Whether the board can only be looked at: a click selects, and nothing can be dragged, drawn or deleted. */
    void setLooksOnly(bool looks) { m_looksOnly = looks; }
    /** Shows the case around the board, as the view `board_case` of the core gives it; nothing with an empty object. */
    void setCase(const QJsonObject &shape);
    const QJsonObject &caseAround() const { return m_case; }
    /** The part of the board that is dragged, empty without one. */
    QString draggedPart() const { return m_drag.what == Dragged::Part ? m_drag.id : QString(); }
    /** Shows the outline of the case, or hides it; the chips at the parts stay. */
    void setCaseShown(bool shown);
    /** What stands beside copper or a wire that joins what the circuit keeps apart. */
    static QString extraWords();

    QPointF toWidget(const QPointF &at) const;
    QPointF toBoard(const QPointF &at) const;
    /** What screen readers were told last. */
    const QString &said() const { return m_said; }
    /** Tells screen readers. */
    void say(const QString &words);

    QSize sizeHint() const override;

signals:
    /** A jumper is wanted for what is selected (R-ELEC-018 C10). */
    void jumperWanted();
    /** Somebody tried to change a board that is linked from KiCad (R-ELEC-020 C9). */
    void readOnlyTried();
    /** A command for this board; `layout` is still to be added. */
    void commandWanted(const QString &type, const QJsonObject &args);
    /** Asks for the view `view` ("spot_preview", "hole_preview" or "trace_preview") with these arguments. */
    void previewWanted(const QString &view, const QJsonObject &args);
    void selectedChanged();
    /** Something of the circuit was clicked that is nothing to select here, or nothing at all. */
    void markPicked(const CircuitMark &mark);
    /** Something is shown or hidden, or the board was turned over. */
    void layersChanged();
    /** Clicks on the board do something else from now on. */
    void toolChanged();
    /** Another connection is the next to make, or none is. */
    void nextChanged();
    /** Something is drawn or held, or no longer. */
    void busyChanged();
    /** The rectangle of a new outline was dragged to this size. */
    void outlineDragged(double width, double height);
    /** A digit was typed while the outline is dragged. */
    void sizeTyped(const QString &text);
    /** Why a click does nothing. */
    void told(const QString &words);
    /** A right click on something: its ID, the point of the screen and that of the board. */
    void menuWanted(const QString &id, const QPoint &at, const QPointF &place);
    /** The selected part is to take its place from this opening in the case. */
    void openingChosen(const QString &part, const QJsonValue &opening);
    /** The chip at a part was clicked, which turns round what follows what. */
    void driveClicked(const QString &part, const QJsonValue &opening);

protected:
    bool event(QEvent *event) override;
    bool focusNextPrevChild(bool next) override;
    void paintEvent(QPaintEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    enum class Dragged { None, Part, Lead, Segment, Bend, Hole, Outline, Area, View };
    /** What the pointer drags since it was pressed. */
    struct Drag {
        Dragged what = Dragged::None;
        QString id;
        int index = 0;           ///< Of the segment, the bend or the lead.
        QPointF from, now;       ///< Points of the board.
        QPoint pressed;          ///< The point of the widget.
        bool started = false;
    };
    /** What waits for the answer to the last question, or for the board to be read again. */
    enum class Waits { Nothing, Drop, Finish, Board };
    /** Copper at a point: where exactly a trace would join it. */
    struct Copper {
        QPointF at;
        bool otherSide = false; ///< It is on the other copper only.
    };
    /** What is under the pointer. */
    struct Hit {
        QString id;
        Dragged drags = Dragged::None;
        int index = 0;
    };

    // hitAt(), copperAt(), routed(), clickRoute(), startDrag() and the keys are in board_paper_input.cpp
    Hit hitAt(const QPointF &at) const;
    Hit partUnder(const QPointF &at) const;
    std::optional<Copper> copperAt(const QPointF &at) const;
    QPointF routed(const QPointF &at, bool straight) const;
    void ask();
    void drop();
    void clickRoute(const QPointF &at);
    QJsonObject dragArgs() const;
    QStringList stops() const;
    void startDrag(const Hit &hit, const QPointF &at, const QPoint &pressed);
    void sendTrace(bool via, bool connect);
    void moveSelected(double x, double y);
    void changed();
    void turnHeldOrSelected(bool flip);
    void removeSelected();
    bool wantsKey(const QKeyEvent &event) const;
    double pixel() const { return 1 / m_zoom; } ///< In millimetres.

    // Boards with holes, in board_paper_holes.cpp
    void readSheet();
    void hoverHoles(const QPointF &at);
    void lightHole(const BoardHole *hole);
    std::optional<Hit> leadAt(const QPointF &at) const;
    QString partAt(const BoardHole &hole) const;
    void askHoles();
    void dropInHoles();
    void turnInHoles();
    bool wantsHoleKey(const QKeyEvent &event) const;
    void pressHoleKey(const QKeyEvent &event);
    void moveCursor(const BoardHole &hole);
    void paintHoles(QPainter &painter);
    void drawNote(QPainter &painter) const;
    bool isMoving() const;

    // Wires, bridges, cuts and what is still to connect, in board_paper_wires.cpp
    bool isLinkTool() const { return m_tool == Tool::Wire || m_tool == Tool::Bridge || m_tool == Tool::CutStrip; }
    QPolygonF holesAt(const QStringList &names) const;
    QPolygonF lineOfWire(const QJsonObject &wire) const;
    QString wireAt(const QPointF &at) const;
    void followNext();
    void tellNext();
    bool skipNext(bool forward);
    bool isTaken(const QString &hole) const;
    bool isBridged(const QString &one, const QString &other) const;
    void clickWire(const BoardHole &hole, bool bends);
    void trailTo(const QPointF &at);
    void endTrail(const QPointF &at);
    void pressLinks(const QPointF &at, bool shift);
    void pressLinkKey(const BoardHole &hole);
    void takeWireBack();
    void lightNext(QPainter &painter, const QTransform &view) const;
    void drawSolder(QPainter &painter, const QPolygonF &points, bool isDrawn) const;
    void drawCut(QPainter &painter, const QPointF &at) const;
    void drawWire(QPainter &painter, const QTransform &view, const QJsonObject &wire, bool isExtra) const;
    void drawLinks(QPainter &painter, const QTransform &view) const;
    void drawTag(QPainter &painter, const QPointF &at, const QString &words, const QColor &colour) const;

    // What is chosen in the circuit, in board_paper_mark.cpp
    bool isLit(const QString &part) const { return part == m_selected || m_mark.parts.contains(part); }
    void lightNet(QPainter &painter, const QTransform &view) const;
    void drawExtras(QPainter &painter) const;

    // Jumpers, in board_paper_jumpers.cpp
    QString jumperPadAt(const QPointF &at) const;
    QString jumperArcAt(const QPointF &at) const;
    std::optional<QPointF> jumperCopperAt(const QPointF &at) const;
    bool isLitJumper(const QJsonObject &jumper) const;
    void drawJumperPads(QPainter &painter, QStringView measure) const;
    void drawJumperArcs(QPainter &painter) const;
    void drawJumperNames(QPainter &painter) const;
    // The case around the board, its openings and the chips at the parts that are tied to one, in board_paper_case.cpp
    QRectF caseBox() const;
    void drawCase(QPainter &painter) const;
    void drawCaseTag(QPainter &painter) const;
    int openingAt(const QPointF &at) const;
    void lightOpening(int opening, bool isSpoken);
    void pressOpening(const QPointF &at);
    void pressOpeningKey(int key);
    void chooseOpening();
    void showChips();
    void placeChips();

    // The drawing of a board to mill, in board_paper_draw.cpp
    QJsonArray restingParts() const;
    void paintBoard(QPainter &painter) const;
    void drawGrid(QPainter &painter) const;
    void drawBoard(QPainter &painter) const;
    void drawLabels(QPainter &painter) const;
    void drawGapTexts(QPainter &painter) const;
    void drawCopper(QPainter &painter, bool top) const;
    void drawPart(QPainter &painter, const QJsonObject &part, bool isGhost) const;
    void drawTrace(QPainter &painter, const QJsonArray &points, double width, const QColor &colour) const;
    void drawHoles(QPainter &painter) const;
    void drawOver(QPainter &painter) const;

    QJsonObject m_board, m_preview, m_held;
    QJsonArray m_findings;
    QJsonObject m_case;
    bool m_isCaseShown = true;
    int m_lit = -1;                       ///< The opening under the pointer, or that of the arrow keys.
    QList<QPointer<QToolButton>> m_chips; ///< One for each of the links of m_case.
    QTransform m_chipsView;               ///< Where the board was when they were placed.
    QList<Gap> m_gaps;
    QString m_selected, m_said;
    CircuitMark m_mark;       ///< What is lit.
    bool m_looksOnly = false;
    std::optional<QPoint> m_tries; ///< Where the button went down on something of a linked board, which a drag does not move.
    Tool m_tool = Tool::Select;
    bool m_isTopActive = false;
    QSet<int> m_hidden;
    Drag m_drag;
    QPointF m_pointer;       ///< On the board, where a held part or the end of a trace is.
    QPolygonF m_route;       ///< The corners of the trace that is drawn, or of the outline of an area.
    std::optional<QPointF> m_goesOn; ///< Where the trace goes on after its via.
    Waits m_waits = Waits::Nothing;
    double m_traceWidth = 0;
    QSizeF m_new;            ///< The outline that is drawn before the board is there.
    double m_newCorner = 0;
    double m_zoom = 4;       ///< Pixels for a millimetre.
    QPointF m_middle;        ///< The point of the board in the middle of the widget.
    bool m_isMoved = false;   ///< The member zoomed or moved the view, which is no longer fitted to the widget.
    bool m_previewIsLatest = false;
    bool m_isPinned = false; ///< The end of the trace stays where a click could not finish it, so that a fix can be clicked.
    HoleSheet m_sheet;       ///< Empty for a board to mill.
    QString m_over, m_cursor; ///< The hole whose joined holes are lit, and that of the arrow keys.
    bool m_isByKeys = false; ///< The part that is held follows the arrow keys, not the pointer.
    QStringList m_wire;       ///< The holes of the wire that is drawn: where it starts and where it bends.
    QStringList m_trail;      ///< The pads of the solder that is drawn.
    bool m_isTrailing = false; ///< The pointer is down while solder is drawn.
    bool m_isFlexible = false;
    bool m_isUnderside = false;
    int m_next = 0;           ///< Which of the unmade connections is next.
    QString m_nextKey;        ///< The ends of that connection; empty while none is shown as the next.
    QPixmap m_background;    ///< The board with its holes, as it was drawn for m_backgroundView.
    QTransform m_backgroundView;
};
