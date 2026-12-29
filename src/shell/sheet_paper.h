/**
 * @file
 * The paper of a drawing sheet with its views and title block (SCR-DRAW-01 E1, E3).
 */
#pragma once

#include "sheet_drawing.h"
#include "sheet_holes.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <utility>

class QLineEdit;
class SheetPaper;

/** A tool that takes the clicks on the paper while it is on, such as Dimension. */
class SheetTool {
public:
    SheetTool() = default;
    SheetTool(const SheetTool &) = delete;
    SheetTool &operator=(const SheetTool &) = delete;
    virtual ~SheetTool() = default;

    /** The pointer is over a point of the paper, in mm. */
    virtual void hover(const QPointF &paper) = 0;
    /** The pointer left the paper. */
    virtual void leave() = 0;
    /** The paper was clicked. */
    virtual void press(const QPointF &paper) = 0;
    /** Draws what the tool shows over the sheet. */
    virtual void paint(QPainter &painter, const SheetPaper &paper) const = 0;
};

/**
 * Draws a sheet as the core's view `sheet` reads it: white paper whatever the colours of the app, its border, the lines of each
 * view in the widths and dashes the sheet gives in mm, and the title block. A view whose part failed or was deleted keeps the lines
 * it had (R-DRW-003 C6, SCR-DRAW-01 S4), grey when the part is gone. Dragging a view moves it in line with the view it was projected
 * from, or freely with Alt (SCR-DRAW-01 I3); clicking a cell of the title block edits it (E3). Dimensions are drawn over their views,
 * amber with an exclamation circle when what they measured is gone (S3); one is chosen with a click, dragged by its label and removed
 * with Delete, and Tab goes through the views, the dimensions, and the hole tables with their rows (A1). A hole table is dragged like
 * a view (E6), and so is the frame of a geometric tolerance; finish symbols and datums keep to their faces. The row under the pointer lights up with its hole on the view, and the other way round (I7).
 */
class SheetPaper : public QWidget {
    Q_OBJECT
public:
    explicit SheetPaper(QWidget *parent = nullptr);

    /** Shows a sheet as read; the lines a view had stay when it now has none because its part failed or is gone. */
    void setSheet(const QJsonObject &sheet);
    /** Shows nothing, and forgets the lines of the views. */
    void clear();
    /** Whether the sheet is being read again (SCR-DRAW-01 S2): the views keep their lines, with a small spinner. */
    void setUpdating(bool updating);
    bool isUpdating() const { return m_updating; }

    /** The sheet as it was read last; empty when none. */
    const QJsonObject &sheet() const { return m_sheet; }
    /** The views, by kind, in the order of the sheet. */
    QStringList kinds() const;
    /** The box of a view on paper in mm, y up; around its middle when it has no box. */
    QRectF boxOf(const QString &kind) const;
    /** Where a point of the paper in mm is in the widget. */
    QPointF screenAt(const QPointF &paper) const;
    /** Where a point of the widget is on paper, in mm. */
    QPointF paperAt(const QPointF &screen) const;
    /** How many lines a view draws now, kept ones included. */
    int linesOf(const QString &kind) const;
    /** What a view says about itself, such as "The part was deleted"; empty when it is fine. */
    QString messageOf(const QString &kind) const;
    /** The view that was clicked last; empty when none. */
    const QString &selected() const { return m_chosen.view; }
    /** Chooses a view, or none. */
    void select(const QString &kind);

    /** How many pixels a mm of paper takes. */
    double factor() const;
    /** The view under a point of the paper, or close to it; empty when none is. */
    QString viewAt(const QPointF &paper) const;
    /** The dimensions of the sheet, as it was read. */
    QJsonArray dimensions() const { return m_sheet[u"dimensions"].toArray(); }
    /** The dimension that is chosen, by ID; empty when none is. Never at once with selected(). */
    const QString &selectedDimension() const { return m_chosen.dimension; }
    /** That dimension as it was read; empty when none is chosen. */
    QJsonObject chosenDimension() const { return dimensionOf(m_chosen.dimension); }
    /** Chooses a dimension, or none. */
    void selectDimension(const QString &id);
    /** The hole tables of the sheet, as it was read. */
    QJsonArray holeTables() const { return m_sheet[u"holeTables"].toArray(); }
    /** The hole table that is chosen, with a row of it when that was clicked or reached with Tab. Never at once with selected(). */
    const TableHole &selectedTable() const { return m_chosen.table; }
    /** That table as it was read; empty when none is chosen. */
    QJsonObject chosenTable() const { return tableOf(m_chosen.table.table); }
    /** Chooses a hole table, or none. */
    void selectTable(const QString &id);
    /** The symbols of faces on the sheet, as it was read. */
    QJsonArray symbols() const { return m_sheet[u"symbols"].toArray(); }
    /** The symbol that is chosen, as it was read; empty when none is. Never at once with selected(). */
    QJsonObject chosenSymbol() const { return symbolOf(m_chosen.symbol); }
    /** Chooses a symbol by its key, which is symbolKey(), or none. */
    void selectSymbol(const QString &key);
    /** What tells a symbol from the others: a face with a finish that is a datum too has two of one mark. */
    static QString symbolKey(const QJsonObject &symbol);
    /** The row that is lit up with its hole: the one under the pointer, else the chosen one. */
    const TableHole &lit() const { return m_hover.table.isEmpty() ? m_chosen.table : m_hover; }
    /** Gives a tool the clicks on the paper, which its owner takes back with null. */
    void setTool(SheetTool *tool);
    /** How a dimension is drawn with its label at another place, as the core's view `dimension_at` gives it: for dragging a label. */
    void setLabelPreview(std::function<QJsonObject(const QJsonObject &dimension, const QPointF &at)> preview) { m_preview = std::move(preview); }
    /** Says for screen readers what is chosen, in the units of the project. */
    void setInches(bool inches) { m_inches = inches; }
    /** What was said last to a screen reader. */
    const QString &said() const { return m_said; }

signals:
    /** A view was dragged: its new middle in mm, and whether Alt was held so that it is placed freely. */
    void moveWanted(const QString &kind, double x, double y, bool free);
    /** A cell of the title block was typed over; empty text gives it back its own value. */
    void cellTyped(const QString &cell, const QString &text);
    /** selected() is different. */
    void selectedChanged();
    /** The label of a dimension was dragged: its new middle in mm. */
    void labelMoved(const QString &dimension, double x, double y);
    /** A hole table was dragged: its new upper left corner in mm. */
    void tableMoved(const QString &table, double x, double y);
    /** The frame of a geometric tolerance was dragged: its new upper left corner in mm. */
    void frameMoved(const QString &tolerance, double x, double y);
    /** Delete was pressed with this dimension, this view or this hole table chosen; the others are empty. */
    void removeWanted(const QString &dimension, const QString &view, const QString &table);
    /** Delete was pressed with this symbol chosen. */
    void removeSymbolWanted(const QJsonObject &symbol);
    /** A dimension was double-clicked. */
    void openWanted(const QString &dimension);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    bool focusNextPrevChild(bool next) override;
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    struct Drag {
        QString kind;
        QPointF from;   ///< Where the mouse was pressed, in mm.
        QPointF middle; ///< The view's middle then.
        QPointF moved;  ///< By how much it is moved now, in mm.
        bool started = false;
    };
    /** A view, a dimension, a hole table or a row of it, or a symbol of a face: what can be chosen, and where Tab stops. */
    struct Stop {
        QString view{}, dimension{};
        TableHole table{};
        QString symbol{};
        bool operator==(const Stop &) const = default;
    };
    /** A hole table, or the frame of a geometric tolerance, that is dragged. */
    struct BoxDrag {
        QString table{}, frame{}; ///< The one that is dragged, by ID; the other is empty.
        QPointF from{}, moved{};  ///< Where the mouse was pressed, and by how much it is moved now, in mm.
        bool started = false;
    };
    /** A label that is dragged. */
    struct LabelDrag {
        QString dimension;
        QPointF from, middle; ///< Where the mouse was pressed, and the middle of the label then, in mm.
        QJsonObject drawn;    ///< As it would be now; empty until it moves.
    };

    void choose(const Stop &stop);
    void trackPointer();
    void say(const QString &words);
    QList<Stop> stops() const;
    QJsonObject viewOf(const QString &kind) const;
    QJsonObject dimensionOf(const QString &id) const;
    QJsonObject tableOf(const QString &id) const;
    QJsonObject symbolOf(const QString &key) const;
    QString symbolAt(const QPointF &paper) const;
    QString dimensionAt(const QPointF &paper) const;
    TableHole tableUnder(const QPointF &paper) const;
    TableHole holeUnder(const QPointF &paper) const;
    QPointF shiftOf(const QJsonObject &view) const;
    void drawDimensions(QPainter &painter) const;
    void drawTables(QPainter &painter) const;
    void drawSymbols(QPainter &painter) const;
    QJsonObject cellAt(const QPointF &paper) const;
    QPointF moved(const QString &kind, const QPointF &by, bool free) const;
    void editCell(const QJsonObject &cell);
    void endEdit(bool keep);
    void drawView(QPainter &painter, const QJsonObject &view) const;
    void drawSpinner(QPainter &painter) const;

    QJsonObject m_sheet;
    QHash<QString, ViewLines> m_kept; ///< The lines of each view, by kind, as they were last drawn.
    Stop m_chosen;
    TableHole m_hover; ///< The row, or the hole, under the pointer.
    Drag m_drag;
    BoxDrag m_boxDrag;
    LabelDrag m_label;
    SheetTool *m_tool = nullptr;
    std::function<QJsonObject(const QJsonObject &, const QPointF &)> m_preview;
    bool m_inches = false;
    QString m_said;
    bool m_updating = false;
    int m_turn = 0; ///< Of the spinner.
    QTimer m_spin;
    QLineEdit *m_edit = nullptr; ///< Over a cell of the title block while it is typed.
    QString m_cell;              ///< That cell.
};

/** The name of a view of a kind, such as "Front" for `front`, "Section A-A" for `section-A` or "Detail B" for `detail-B`. */
QString viewName(const QString &kind);
/** The same as a heading: "Front view", "Section A-A". */
QString viewTitle(const QString &kind);
/** The same within a sentence: "front view", "section A-A". */
QString viewInWords(const QString &kind);
