/**
 * @file
 * The picture of the ends of glued-up boards with their rings (SCR-WOOD-05 E3).
 */
#pragma once

#include <QList>
#include <QWidget>

/** One board of a panel, seen on its end. */
struct BoardEnd {
    double width = 0;    ///< In mm.
    bool ringsUp = true; ///< The rings open upwards; those of the next board are turned over.

    bool operator==(const BoardEnd &) const = default;
};

/** The ends of the boards side by side, as wide as they really are to each other (R-WOOD-010 C6). */
class BoardEnds : public QWidget {
    Q_OBJECT
public:
    explicit BoardEnds(QWidget *parent = nullptr);

    void show(const QList<BoardEnd> &boards);
    const QList<BoardEnd> &boards() const { return m_boards; }
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QList<BoardEnd> m_boards;
};
