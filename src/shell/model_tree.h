/**
 * @file
 * The parts of the project as a list, with the sketches beside them.
 */
#pragma once

#include "project.h"
#include "rebuild_state.h"
#include "selection.h"

#include <QHash>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTabWidget>

class BodyProcesses;
class NameField;
class ProcessFilter;
class SketchLinks;
class SketchShelf;
class QIcon;
class QKeyEvent;
class QLabel;
class QMenu;
class QTreeWidget;
class QTreeWidgetItem;

/** The model tree, SCR-SHELL-02.E5: the parts and their features, with the tab for sketches beside them. */
class ModelTree : public QTabWidget {
    Q_OBJECT
public:
    /** A tree of a project that shows and changes the selection; both must live longer. */
    ModelTree(Project &project, Selection &selection, QWidget *parent = nullptr);

    /** Marks the sketch that is open; none for an empty ID. */
    void showOpen(const QString &sketch);

    /** Shows how the steps and parts stand after a rebuild. */
    void showMarks(const StepMarks &marks);

    /** What the tree says of a step that is a reference (R-XCH-008 C4, C5). */
    struct Reference {
        QString file; ///< The file that it came from.
        bool isHidden = false;
        bool operator==(const Reference &) const = default;
    };
    /** Marks these steps, by ID, as references: with a padlock, and with moving and hiding in their menus. */
    void showReferences(const QHash<QString, Reference> &references);

    /** What the tree says of a library part that was inserted (SCR-LIB-02 E8, S5). */
    struct Inserted {
        QString mode;        ///< `reference`, `part`, `footprint` or `mount`.
        bool isFree = false; ///< Joined to nothing.
        QString newer;       ///< A newer version that the library has, which it may be updated to (R-LIB-007 C6); empty otherwise.
        bool isBought = false;  ///< A bought part is not exported, whatever its mode.
        bool isMachine = false; ///< A machine is a Reference only (R-LIB-012 C1).
        bool hasMount = false;  ///< Can be a Part + mount (R-ASM-007).
        bool hasStandoffs = false; ///< Its mount are standoffs, so people read Part + standoffs (R-ELEC-023 C3).
        bool operator==(const Inserted &) const = default;
    };
    /** Marks these steps, by ID, as inserted library parts: a chip with their mode (UXR-LIB-002 C1), and Insert as in their menus. */
    void showInserted(const QHash<QString, Inserted> &inserted);

    /** A board of the circuit. */
    struct Board {
        QString id, name;
        int wires = 0;
        QString linked; ///< What the chip of a board that is linked from KiCad tells; empty for the others.
        QStringList jumpers;    ///< Of a board to mill, by name (R-ELEC-018 C5).
        bool isMilled = false;  ///< It has the chip CNC; a board that is linked from KiCad has its own.
        bool operator==(const Board &) const = default;
    };
    struct Cable {
        QString name;
        bool isInChain = false;
        bool operator==(const Cable &) const = default;
    };
    /** Lists the circuit with its `parts`, by designator, its cables and its boards below the parts of the model; the circuit's tooltip is `circuit`. */
    void showBoards(const QList<Board> &boards, const QStringList &parts, const QList<Cable> &cables, const QString &circuit);
    /** Selects a part of the model in the list, as a click does. */
    void choosePart(const QString &part);
    /** Selects the rows of these parts of the circuit, which are lit in the views of the circuit (R-ELEC-014 C3). */
    void showCircuitMark(const QStringList &parts);

    /** What the tree says of the travel box of a machine (SCR-LIB-02 E9). */
    struct Travel {
        bool isShown = true;
        QStringList inside; ///< The names of the bodies that reach into it (R-LIB-012 C4).
        bool operator==(const Travel &) const = default;
    };
    /** Marks these steps, by ID, as machines with a travel box, which their menus show and hide. */
    void showTravel(const QHash<QString, Travel> &travel);
    /** The menu of the mode chip of an inserted library part (R-LIB-013 C4); the caller owns it. */
    QMenu *modeMenu(const QString &id);

    /** Puts a name field over the row of a part, step or sketch, in the list that is shown (R-APP-028 C1). */
    void rename(const QString &id);
    /** The right-click menu of the row of a part, step or sketch (SCR-MODEL-01.E2); the caller owns it. */
    QMenu *rowMenu(const QString &id);
    /** The part whose row alone is selected in the tree, not one of its steps; none otherwise (R-APP-029 C1). */
    const QString &chosenPart() const { return m_chosenPart; }
    /** The page of the Sketches tab, SCR-SKETCH-06. */
    SketchShelf &shelf() const { return *m_shelf; }
    /** The process of each body, which the chips show and change (SCR-WOOD-09). */
    BodyProcesses &processes() const { return *m_processes; }
    /** The chips and the menu entries of the linked sketches (SCR-SKETCH-07.E1, E2). */
    SketchLinks &links() const { return *m_links; }

signals:
    /** A sketch is to be opened: Enter on its row, or Edit sketch in its menu (R-APP-028 C9). */
    void openWanted(const QString &sketch);
    /** A board is to be opened: Enter or a double click on its row, or Open in its menu (SCR-ELEC-01 I1). */
    void boardWanted(const QString &layout);
    /** The schematic is to be opened: Enter or a double click on the circuit, or Open schematic in its menu (SCR-ELEC-03 I1). */
    void schematicWanted();
    /** A part of the circuit was chosen here, or something of the model instead of one: none. */
    void circuitPartChosen(const QString &part);
    /** Export for cutting in the menu of a sketch (DLG-EXPORT-02 I1). */
    void cuttingWanted(const QString &sketch);
    /** Edit in the menu of a step that is not a sketch. */
    void editWanted(const QString &step);
    /** Move… in the menu of a reference. */
    void moveWanted(const QString &step);
    /** Insert as in the menu of an inserted library part: `reference`, `part` or `footprint` (R-LIB-004 C3). */
    void modeWanted(const QString &step, const QString &mode);
    /** Travel envelope in the menu of a machine: its travel box is to be shown or hidden. */
    void travelWanted(const QString &step, bool shown);
    /** "Update to version …" in the menu of an inserted library part of which the library has a newer version (R-LIB-007 C6). */
    void updateWanted(const QString &step);
    /** Hide or Show in the menu of a reference. */
    void hideWanted(const QString &step, bool hidden);
    /** Make it move in the menu of a part or of a body: it is to be joined to another part in the assembly (R-ASM-006 C8). */
    void makeItMoveWanted(const QString &id);
    /** Enclosure from board in the menu of a board or a module: a case is to be made around it (DLG-ELEC-03 I1). */
    void enclosureWanted(const QString &board);
    /** Delete in the menu of a step or a sketch. */
    void removeWanted(const QString &step);
    /** A part or something in it was chosen here. */
    void partChosen(const QString &part);
    /** chosenPart() changed. */
    void chosenChanged();
    /** Rows of steps of a part were selected here, or none for the part's own row (R-VIEW-017 C1, C3). */
    void stepsChosen(const QString &part, const QStringList &steps);

protected:
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showParts();
    void addBoards(const QSet<QString> &closed);
    void showSketches();
    void markRows();
    void markReference(QTreeWidgetItem &row, const QIcon &lock);
    void markInserted(QTreeWidgetItem &row);
    void markProcess(QTreeWidgetItem &row, const QIcon &lock);
    void filterRows();
    void showChip(QTreeWidgetItem &row, const Inserted &inserted);
    void addModes(QMenu &menu, const QString &id, const Inserted &inserted);
    void addEnclosure(QMenu &menu, const QString &id);
    void addTravel(QMenu &menu, const QString &id);
    void addModeMenu(QMenu &menu, const QString &id);
    void showSelection();
    void openRow(const QTreeWidgetItem *row);
    void select(const QTreeWidget &list);
    bool keyOfList(QTreeWidget &list, const QKeyEvent &key);
    QTreeWidgetItem *rowOf(const QString &id) const;
    void placeField();
    void askTags(const QString &sketch);

    Project &m_project;
    Selection &m_selection;
    BodyProcesses *m_processes; ///< Before what lists the rows: it reads a change of the project first.
    SketchLinks *m_links;
    ProcessFilter *m_filter;
    QTreeWidget *m_tree = nullptr;
    QList<Board> m_boards;
    QList<Cable> m_cables;
    QString m_circuit;
    QStringList m_circuitParts; ///< Of the circuit, by designator.
    QStringList m_litParts;     ///< Those of them that are selected.
    QLabel *m_empty;
    QTreeWidget *m_sketches;
    QLabel *m_noSketches;
    SketchShelf *m_shelf;
    QString m_open;
    StepMarks m_marks;
    QHash<QString, Reference> m_references;
    QHash<QString, Inserted> m_inserted;
    QHash<QString, Travel> m_travel;
    QHash<QString, QTreeWidgetItem *> m_rows;  ///< By the ID of the feature.
    QHash<QString, QTreeWidgetItem *> m_cards; ///< Of the Sketches tab, by the ID of the sketch.
    bool m_showing = false;
    QPointer<NameField> m_field; ///< Over the row that is renamed, while it is.
    QString m_renaming;          ///< The ID of that row.
    QString m_chosenPart;
};
