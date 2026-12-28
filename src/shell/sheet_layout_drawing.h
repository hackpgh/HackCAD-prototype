/**
 * @file
 * How the parts on a sheet are drawn, the same in the window, on a printer and in a PDF (R-WOOD-018).
 */
#pragma once

#include "sheet_pdf.h"

#include <QColor>
#include <QCoreApplication>
#include <QList>
#include <QString>

class QJsonObject;
class QPainter;
class QRectF;

/** The sheets of the core's view `sheet_layout`, with their words. */
class SheetLayoutDrawing {
    Q_DECLARE_TR_FUNCTIONS(SheetLayoutDrawing)
public:
    /** The colours and strokes of a drawing. */
    struct Look {
        QColor ink, quiet, sheet, part, cut; ///< Words and edges, grain lines, what is left over, the parts, and the first saw cuts.
        double line = 1;                     ///< The width of an edge, in steps of the painter.
    };

    /** What a page is printed on. */
    struct Paper {
        QSizeF size; ///< In mm.
        QString name;
    };

    /** "Plywood, 3/4 in (birch) · sheet 1 of 2 · 81 % used". */
    static QString heading(const QJsonObject &stock, qsizetype sheet);
    /** The parts of a sheet as a list: "1 · Side panel · 60 × 11 1/4 in · grain along the sheet". */
    static QStringList parts(const QJsonObject &stock, qsizetype sheet);
    /**
     * Draws a sheet to scale with the font of the painter: its parts with their names and sizes, or their numbers in the list where
     * these do not fit, the grain, and the first three cuts with a number.
     */
    static void paint(QPainter &painter, const QRectF &into, const QJsonObject &stock, qsizetype sheet, const Look &look);
    /** The page of a sheet. @param kerf what a cut takes, in words @param project words in the upper right corner */
    static PaperPage page(const QJsonObject &stock, qsizetype sheet, const QString &kerf, const QString &project, const Paper &paper);
    /** A page for each sheet, the drawing above the list of its parts. @param onLetter Letter paper, else A4; both on their side */
    static QList<PaperPage> pages(const QJsonObject &layout, const QString &project, bool onLetter);
    /** The paper of the pages. */
    static QSizeF paperSize(bool onLetter) { return onLetter ? QSizeF(279.4, 215.9) : QSizeF(297, 210); }
    static QString paperName(bool onLetter) { return onLetter ? QStringLiteral("Letter") : QStringLiteral("A4"); }
};
