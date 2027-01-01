/**
 * @file
 * The page of a circuit board over the 3D view (SCR-ELEC-02), and of a board with holes (SCR-ELEC-01): the layers, the board, and what is wrong with a fix beside it.
 */
#pragma once

#include "board_paper.h"
#include "circuit_views.h"

#include <QFrame>
#include <QList>
#include <QPair>
#include <QString>

#include <functional>

class QComboBox;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QToolButton;
struct LibraryInsertion;

/** Something that helps with what a message says: the words of a button and what it does (UXR-ELEC-003 C2). */
struct BoardFix {
    QString label;
    std::function<void()> run;
};

/** Lies over the 3D view while a board is drawn. It takes parts that are dragged in from the library. */
class BoardPage : public QFrame {
    Q_OBJECT
public:
    /** @param needsWindow the view's picture is drawn by the graphics card into a window of its own */
    BoardPage(QWidget &view, bool needsWindow);

    BoardPaper &paper() const { return *m_paper; }
    /** The views of the circuit, of which one can be the board that paper() draws. */
    CircuitViews &views() const { return *m_views; }
    /** Shows these views; the page is named after the open board, or after the first view when no board is open in them. */
    void showViews(const QList<CircuitViews::Pane> &panes);
    /** Shows the page over the whole view or hides it. */
    void showPage(bool shown);
    /** Lists the boards of the project, as ID and name; the list shows when there are several. */
    void showBoards(const QList<QPair<QString, QString>> &boards, const QString &open);
    /** Whether it is a board with holes, which has no layers and is no body in 3D; `name` says which kind. */
    void showKind(bool isProto, const QString &name);
    /** Lists the sketches that can be shown over the board beside the outline of the case, as ID and name. */
    void showReferences(const QList<QPair<QString, QString>> &sketches);
    /** The sketch that is shown over the board; empty when none is. */
    QString reference() const;
    /** Says something below the board, with buttons for what helps; empty words take the row away. */
    void say(const QString &words, const QList<BoardFix> &fixes = {});
    /** What is said now. */
    QString said() const;

signals:
    /** Wire, Bridge or Cut strip was clicked; Select when it was on. */
    void toolWanted(BoardPaper::Tool tool);
    /** "Board to 3D" was clicked. */
    void solidWanted();
    /** "Top copper" was clicked on a board that has copper on the bottom only. */
    void topMissing();
    /** "Make jumper" or "Make trace" was clicked, for what is selected. */
    void jumperWanted();
    void traceWanted();
    /** "Milled board" (`milled`) or "Perfboard" (`perfboard`) was chosen under "Promote". */
    void promoteWanted(const QString &type);
    void boardChosen(const QString &layout);
    /** Another sketch is shown over the board, or none. */
    void referenceChanged();
    /** A part of the library is dragged over the board for the first time. */
    void carried(const LibraryInsertion &insertion);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QWidget *makeStrip();
    QWidget *makeLinks();
    QWidget *makeJumpers();
    QWidget *makePromote();
    QComboBox *makeReference();
    void showLayers();
    void showLinks();

    void nameAs(CircuitView view, const QString &name);

    BoardPaper *m_paper;
    CircuitViews *m_views = nullptr;
    bool m_isProto = false;
    QString m_kind;
    QToolButton *m_top = nullptr, *m_bottom = nullptr, *m_other = nullptr, *m_silk = nullptr, *m_drill = nullptr;
    QToolButton *m_wire = nullptr, *m_bridge = nullptr, *m_cut = nullptr, *m_underside = nullptr;
    QComboBox *m_boards = nullptr, *m_reference = nullptr;
    QWidget *m_layers = nullptr, *m_links = nullptr, *m_jumpers = nullptr;
    QPushButton *m_solid = nullptr;
    QWidget *m_message = nullptr;
    QLabel *m_words = nullptr;
    QHBoxLayout *m_fixes = nullptr;
};
