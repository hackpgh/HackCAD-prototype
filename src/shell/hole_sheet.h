/**
 * @file
 * The holes of a breadboard, perfboard, stripboard or bus-pattern board as they are drawn and found (SCR-ELEC-01).
 */
#pragma once

#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QSizeF>
#include <QString>

class QFont;
class QPainter;
class QTransform;

/** One hole of the board. */
struct BoardHole {
    QString name; ///< `a18`, or `+3` and `bottom-3` on a rail; on the second of several breadboards `2:a18`.
    QString row;  ///< `a`, or `+` and `bottom-`; with the number of the board before it, as in the name.
    int board = 1;
    int column = 0;
    QPointF at;    ///< In mm from the middle of the board, y up.
    int group = 0; ///< What is joined to it (R-ELEC-005 C1).
    bool isRail() const { return row.endsWith(u'+') || row.endsWith(u'-'); }
    /** The row as it is printed on the board: without its number. */
    QString printedRow() const { return row.section(u':', -1); }
};

/** The holes that the view `proto_board` of the core lists. Points of the widget come from the transform that is handed in. */
class HoleSheet {
public:
    static constexpr double PITCH = 2.54; ///< Between two holes, in mm.

    void read(const QJsonObject &board);
    bool isEmpty() const { return m_holes.isEmpty(); }
    const QList<BoardHole> &holes() const { return m_holes; }
    QSizeF size() const { return m_size; }
    /** A hole by its name; none when the board has no such hole. */
    const BoardHole *named(const QString &name) const;
    /** The nearest hole within `reach` mm; none when none is. */
    const BoardHole *nearest(const QPointF &at, double reach) const;
    /** The next hole in a direction, of which one number is 1 or -1 and the other 0; the same hole at the edge. */
    const BoardHole *next(const BoardHole &from, int right, int up) const;
    /** What is joined in a group: `runs`, `legs`, `wires` and `nets`. */
    QJsonObject joined(int group) const { return m_board[u"joined"][group].toObject(); }

    /** Draws the board with its copper, its holes and their names; `font` is that of the names. */
    void draw(QPainter &painter, const QTransform &view, const QFont &font) const;
    /**
     * Lights the holes of a group: a band with a dark rim along them and a square around each, so that no colour is needed
     * (UXR-ELEC-002). With `isNext` they are what the next wire joins: a white band with a blue rim.
     */
    void light(QPainter &painter, const QTransform &view, int group, bool isNext = false) const;

private:
    void drawCopper(QPainter &painter, const QTransform &view) const;
    void drawNames(QPainter &painter, const QTransform &view, const QFont &font) const;
    void drawNumbers(QPainter &painter, const QTransform &view, int board) const;
    bool isBreadboard() const { return m_board[u"type"].toString().startsWith(u"breadboard"); }
    /** How many breadboards stand side by side. */
    int boards() const { return m_holes.isEmpty() ? 1 : m_holes.last().board; }
    /** The edges of one of them, in mm. */
    QRectF edgesOf(int board) const;

    QJsonObject m_board;
    QList<BoardHole> m_holes;
    QSizeF m_size;
};

/** A ring with a tick where a leg lands well, and with a cross where it does not (R-ELEC-004 C6). */
void drawLegMark(QPainter &painter, const QPointF &at, double radius, bool isGood);
