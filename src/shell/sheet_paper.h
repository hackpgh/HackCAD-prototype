/**
 * @file
 * The paper of a drawing sheet with its views and title block (SCR-DRAW-01 E1, E3).
 */
#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QWidget>

class QLineEdit;

/**
 * Draws a sheet as the core's view `sheet` reads it: white paper whatever the colours of the app, its border, the lines of each
 * view in the widths and dashes the sheet gives in mm, and the title block. A view whose part failed or was deleted keeps the lines
 * it had (R-DRW-003 C6, SCR-DRAW-01 S4), grey when the part is gone. Dragging a view moves it in line with the view it was projected
 * from, or freely with Alt (SCR-DRAW-01 I3); clicking a cell of the title block edits it (E3).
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
    const QString &selected() const { return m_selected; }
    /** Chooses a view, or none. */
    void select(const QString &kind);

signals:
    /** A view was dragged: its new middle in mm, and whether Alt was held so that it is placed freely. */
    void moveWanted(const QString &kind, double x, double y, bool free);
    /** A cell of the title block was typed over; empty text gives it back its own value. */
    void cellTyped(const QString &cell, const QString &text);
    /** selected() is different. */
    void selectedChanged();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    /** What is kept of a view between reads. */
    struct Kept {
        QJsonArray lines, centres;
    };
    struct Drag {
        QString kind;
        QPointF from;   ///< Where the mouse was pressed, in mm.
        QPointF middle; ///< The view's middle then.
        QPointF moved;  ///< By how much it is moved now, in mm.
        bool started = false;
    };

    double factor() const;
    QJsonObject viewOf(const QString &kind) const;
    QString viewAt(const QPointF &paper) const;
    QJsonObject cellAt(const QPointF &paper) const;
    QPointF moved(const QString &kind, const QPointF &by, bool free) const;
    void editCell(const QJsonObject &cell);
    void endEdit(bool keep);
    void drawView(QPainter &painter, const QJsonObject &view) const;
    void drawTitle(QPainter &painter) const;
    void drawSpinner(QPainter &painter) const;

    QJsonObject m_sheet;
    QHash<QString, Kept> m_kept; ///< The lines of each view, by kind, as they were last drawn.
    QString m_selected;
    Drag m_drag;
    bool m_updating = false;
    int m_turn = 0; ///< Of the spinner.
    QTimer m_spin;
    QLineEdit *m_edit = nullptr; ///< Over a cell of the title block while it is typed.
    QString m_cell;              ///< That cell.
};

/** The name of a view of a kind, such as "Front" for `front`. */
QString viewName(const QString &kind);
