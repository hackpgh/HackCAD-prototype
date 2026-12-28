#pragma once

/**
 * @file
 * The pages of the printed plans, small and in their order; dragging one moves its sheet (DLG-WOOD-03.E4, I2).
 */

#include "sheet_pdf.h"

#include <QListWidget>
#include <QStringList>
#include <QTimer>

class QKeyEvent;
class QMouseEvent;
class QPaintEvent;

/**
 * Shows the pages three in a row. A page is dragged with the pointer, or moved with Alt and an arrow key; all pages of its sheet go
 * with it. The pictures are painted one after the other, so that the window goes on working with a hundred of them.
 */
class PlanThumbnails : public QListWidget {
    Q_OBJECT
public:
    explicit PlanThumbnails(QWidget *parent = nullptr);

    /** Shows these pages. @param sheets the key of the sheet of each page @param names what stands under each */
    void setPages(const QList<PaperPage> &pages, const QStringList &sheets, const QStringList &names);
    /** Whether pictures are still missing. */
    bool isPainting() const { return m_painting.isActive(); }
    QSize sizeHint() const override { return m_wanted; }

signals:
    /** A sheet is wanted before another one; after all of them when `before` is empty. */
    void moveWanted(const QString &sheet, const QString &before);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void showSizes();
    void paintNext();
    void stopDrag();
    int placeAt(QPoint point) const;
    void move(int page, int place);

    QSize m_wanted; ///< With three pages in a row.
    QList<PaperPage> m_pages;
    QStringList m_sheets;
    QTimer m_painting;
    int m_next = 0; ///< The first page without its picture.
    QPoint m_pressed;
    int m_taken = -1; ///< The page under the pointer when the button went down.
    int m_place = -1; ///< The page before which it would go; -1 while nothing is dragged.
};
