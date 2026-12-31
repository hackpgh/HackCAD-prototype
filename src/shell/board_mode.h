/**
 * @file
 * The tools Add board, Place part, Route and Design check: a circuit board that is drawn in the app (SCR-ELEC-02, R-ELEC-008 to R-ELEC-011).
 */
#pragma once

#include "apart_reader.h"
#include "board_page.h"
#include "board_panel.h"
#include "status_block.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPair>
#include <QPointer>
#include <QString>
#include <QTimer>

#include <optional>

class AddBoardDialog;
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
    /** Whether an answer of the core is awaited. */
    bool isReading() const;

    std::optional<QString> hint() const override;
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    QWidget *overView() const override { return m_page; }
    bool wantsEscape() const override;
    void escape() override;
    void projectStarted() override;
    void workspaceLeft() override { close(); }

private:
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
    void ask(const QString &why);
    void beginNew();
    void make();
    void makeProto(const QJsonObject &args);
    void endNew();
    bool openForTool(bool needsCopper = false);
    void open(const QString &layout);
    void showPage();
    void close();
    void showSolid();
    void read();
    void takeBoard(const QJsonObject &board);
    void showPanel();
    void check();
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
    bool isProto() const { return m_board.contains(u"joined"); }
    /** What kind of board is open: "Perfboard". */
    QString kindName() const;
    void readNow();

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
    QList<QPair<QString, QString>> sketches() const;

    const ModeHost m_host;
    QPointer<BoardPage> m_page;
    QPointer<BoardPanel> m_panel;
    QPointer<AddBoardDialog> m_dialog;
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
    std::optional<Question> m_next; ///< Asked while the last preview was still worked out.
    ApartReader m_reader, m_protoReader, m_checker, m_trace, m_spot, m_legs; ///< Last, as they deliver to what is above.
};
