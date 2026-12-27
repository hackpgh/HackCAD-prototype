#include "page_printing.h"

#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPrintDialog>
#include <QPrinter>

#include <algorithm>

void setUpPrinter(QPrinter &printer, const QList<PaperPage> &pages, const QString &title) {
    const auto &size = pages.first().size;
    const bool lies = size.width() > size.height();
    const QPageSize paper(lies ? size.transposed() : size, QPageSize::Millimeter, pages.first().name, QPageSize::FuzzyMatch);
    printer.setDocName(title);
    printer.setCreator(QStringLiteral("HackCAD"));
    printer.setFullPage(true); // the margins are in the drawing
    printer.setPageLayout(QPageLayout(paper, lies ? QPageLayout::Landscape : QPageLayout::Portrait, QMarginsF(), QPageLayout::Millimeter));
}

bool drawOn(QPrinter &printer, const QList<PaperPage> &pages) {
    const auto first = printer.fromPage() > 0 ? printer.fromPage() - 1 : 0;
    const auto last = printer.toPage() > 0 ? std::min<qsizetype>(printer.toPage(), pages.size()) : pages.size();
    QPainter painter;
    if (!painter.begin(&printer))
        return false;
    const double perMm = printer.resolution() / 25.4;
    for (qsizetype i = first; i < last; ++i) {
        if (i > first && !printer.newPage())
            return false;
        painter.save();
        pages[i].draw(painter, perMm);
        painter.restore();
    }
    return painter.end();
}

bool printPages(QWidget &over, const QList<PaperPage> &pages, const QString &title) {
    QPrinter printer(QPrinter::HighResolution);
    setUpPrinter(printer, pages, title);
    QPrintDialog dialog(&printer, &over);
    dialog.setOption(QAbstractPrintDialog::PrintPageRange);
    dialog.setMinMax(1, int(pages.size()));
    return dialog.exec() != QDialog::Accepted || drawOn(printer, pages);
}
