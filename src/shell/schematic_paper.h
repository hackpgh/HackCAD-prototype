/**
 * @file
 * The schematic as it is drawn (SCR-ELEC-03): the symbols, lines, dots and names that the core has laid out (R-ELEC-015).
 */
#pragma once

#include "circuit_mark.h"

#include <QJsonObject>
#include <QPoint>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QWidget>

class QPainter;

/**
 * Draws what the view `schematic` of the core gives and says what is clicked. A symbol can be dragged and turned; the circuit itself
 * cannot be changed here: who tries to is told so by readOnlyTried().
 */
class SchematicPaper : public QWidget {
    Q_OBJECT
public:
    explicit SchematicPaper(QWidget *parent = nullptr);

    /** Shows a drawing as the core gives it. It stays where it is unless there was none or it still shows as a whole. */
    void setDrawing(const QJsonObject &drawing);
    const QJsonObject &drawing() const { return m_drawing; }
    /** Lights a part, a net or a connection. */
    void setMark(const CircuitMark &mark);
    /** The parts of the drawing that are lit. */
    QStringList litParts() const;
    /** Whether the lines and names of a net are lit. */
    bool isLit(const QString &net) const { return !net.isEmpty() && net == m_mark.net; }

    /** Shows the whole drawing. */
    void fit();
    /** What is at a point of the widget; empty when nothing is. */
    CircuitMark markAt(const QPointF &at) const;
    QPointF toWidget(const QPointF &at) const;
    QPointF toDrawing(const QPointF &at) const;
    /** Whether a symbol is held by the pointer. */
    bool isMoving() const { return m_isDown && m_isOnPart && m_isDragged && !m_moved.isEmpty(); }
    /** Puts a symbol that is held, or whose new place was refused, back where the drawing has it. */
    void giveUp();
    /** What screen readers were told last. */
    const QString &said() const { return m_said; }
    /** What is said about a part: "R1, 220 Ω, 1: D9, 2: LED anode". */
    QString wordsOf(const QString &part) const;

    QSize sizeHint() const override;

signals:
    /** Something was chosen, or nothing any more. */
    void markPicked(const CircuitMark &mark);
    /** Somebody tried to draw or delete something. */
    void readOnlyTried();
    /** A symbol is to stand at this step of the grid, turned by these degrees. */
    void symbolMoved(const QString &part, const QPoint &to, int turn);

protected:
    bool event(QEvent *event) override;
    bool focusNextPrevChild(bool next) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    QJsonObject partOf(const QString &designator) const;
    void putSymbol(const QString &part, const QPoint &by, int turns);
    void drawMoved(QPainter &painter) const;
    void drawPart(QPainter &painter, const QJsonObject &part) const;
    void drawNet(QPainter &painter, const QJsonObject &net) const;
    void drawStrokes(QPainter &painter, const QJsonValue &strokes, const QColor &colour, double width) const;
    void drawText(QPainter &painter, const QJsonValue &text, const QColor &colour) const;

    QJsonObject m_drawing;
    CircuitMark m_mark;
    QString m_said;
    double m_zoom = 1; ///< Pixels for a unit of the drawing.
    QPointF m_middle;  ///< The point of the drawing in the middle of the widget.
    bool m_isMoved = false;
    QPointF m_pressed; ///< Where the button went down, while m_isDown.
    bool m_isDown = false, m_isOnPart = false, m_isDragged = false;
    QString m_moved; ///< The symbol that is held, or that waits for the drawing with its new place.
    QPoint m_by;     ///< By how many steps of the grid it is beside its place in the drawing.
};
