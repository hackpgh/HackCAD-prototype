/**
 * @file
 * Pages of paper, drawn as the PDF and the printer draw them, in a dialog.
 */
#pragma once

#include "sheet_pdf.h"

#include <QList>
#include <QWidget>

class QPaintEvent;

/** Shows one page, or several in rows of two, as large as there is room for. */
class PagePreview : public QWidget {
public:
    PagePreview();

    /** Shows these pages, all as large as the first; nothing while there are none. */
    void setPages(const QList<PaperPage> &pages);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QList<PaperPage> m_pages;
};
