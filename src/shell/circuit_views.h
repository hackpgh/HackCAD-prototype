/**
 * @file
 * The switcher Board, Breadboard, Schematic over the page of a circuit, and the views it shows, one or two side by side (R-ELEC-014).
 */
#pragma once

#include "circuit_mark.h"
#include "widget_forwards.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QWidget>

#include <optional>

class BoardPaper;
class QAction;
class QHBoxLayout;
class QLabel;
class QSplitter;
class QToolButton;
class SchematicPaper;

/**
 * Holds what each view draws on and arranges it. It knows nothing of the circuit: whoever owns it says what a view shows, and is
 * told what was clicked.
 */
class CircuitViews : public QWidget {
    Q_OBJECT
public:
    /** What a view shows. */
    enum class Shows {
        Edited,  ///< The board that is open, with its buttons; only one view can.
        Looked,  ///< Another board, which is only looked at.
        Drawing, ///< The schematic.
        Offer,   ///< There is no board of this kind: what can be made.
    };
    /** One of the views that are open. */
    struct Pane {
        CircuitView view;
        Shows shows;
    };

    /** `edited` is where the open board is drawn, and `strip` its buttons; both move in here. */
    CircuitViews(BoardPaper *edited, QWidget *strip);

    /** Shows these views, from the left. */
    void arrange(const QList<Pane> &panes);
    /** Adds a button to the end of the switcher. */
    void addButton(QWidget *button);

    SchematicPaper &schematic() const { return *m_schematic; }
    /** The board beside the open one. */
    BoardPaper &looked() const { return *m_looked; }

    /** Whether "Show as breadboard" is offered where there is no breadboard, as the circuit has parts for one. */
    void offerBreadboard(bool isOffered);
    /** The button for a breadboard of the whole circuit while a board with holes is open; empty for none. */
    void setBreadboardButton(const QString &words, const QString &tip);
    /** Shows which symbols the schematic has: "ansi" or "iec". */
    void showStyle(const QString &style);

    /** What a view is called: "Schematic". */
    static QString nameOf(CircuitView view);

signals:
    /** A view was clicked, to be the only one. */
    void wanted(CircuitView view);
    /** A view is to be shown beside the first one; none when only one is to be shown. */
    void besideWanted(std::optional<CircuitView> view);
    /** "Add board" was clicked in a view without a board. */
    void boardWanted();
    /** "Show as breadboard", or the button of setBreadboardButton(), was clicked. */
    void breadboardWanted();
    /** Other symbols were chosen for the schematic. */
    void styleWanted(const QString &style);
    /** "Tidy layout" was clicked. */
    void tidyWanted();
    /** "Edit here" was clicked over the board that is only looked at. */
    void editWanted();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    /** A view with the words over it. */
    struct Column {
        QWidget *widget = nullptr;
        QHBoxLayout *head = nullptr;
        QLabel *name = nullptr, *purpose = nullptr;
    };

    Column addColumn(const QString &name, QWidget *content);
    QWidget *makeSwitch();
    void addDrawingFields();
    void showWords();
    QWidget *makeOffer(CircuitView view);
    const Column &columnOf(const Pane &pane) const;

    BoardPaper *m_looked;
    SchematicPaper *m_schematic;
    QWidget *m_bar = nullptr;
    QHBoxLayout *m_row = nullptr;
    QSplitter *m_splitter = nullptr;
    Column m_edited, m_look, m_drawing;
    QHash<CircuitView, Column> m_offers;
    QHash<CircuitView, QToolButton *> m_buttons;
    QHash<CircuitView, QAction *> m_beside;
    QAction *m_alone = nullptr;
    QPushButton *m_offered = nullptr, *m_breadboard = nullptr;
    QComboBox *m_style = nullptr;
    bool m_isSplit = false;
};
