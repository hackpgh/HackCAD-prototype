/**
 * @file
 * The tables of the cut list and of the lumber order: how they are set up, filled and printed (SCR-WOOD-08 A1).
 */
#pragma once

#include "sheet_pdf.h"

#include <QCoreApplication>
#include <QList>
#include <QSizeF>
#include <QString>
#include <QStringList>

class QPainter;
class QTableWidget;

/** Tables of words that nobody edits, in which a row is chosen as a whole. */
class CutTables {
    Q_DECLARE_TR_FUNCTIONS(CutTables)
public:
    /** A line of a printed table. */
    struct Line {
        QStringList cells; ///< One when it goes over the whole width.
        bool isBold = false;
    };
    /** A page with a table: its title, words on the right of it, the headers, and as many lines as have room. */
    struct Page {
        QSizeF size; ///< In mm.
        QString title, corner;
        QStringList heads;
        QList<double> shares; ///< Of the width for each column.
        QList<Line> lines;
    };

    /** An empty table with these headers, named for tests and screen readers. */
    static QTableWidget *make(const QString &name, const QString &accessibleName, const QStringList &heads);
    /** Adds a row of cells; its number. */
    static int addRow(QTableWidget &table, const QStringList &cells, const QString &tip = {});
    /** Adds a row that names the group of those below it over all columns; its number. */
    static int addHeading(QTableWidget &table, const QString &words);
    /** Whether a row is such a heading. */
    static bool isHeading(const QTableWidget &table, int row);

    /**
     * What a table shows as pages with its headers on each.
     * @param title over the table on each page
     * @param shares of the width for each column
     * @param below lines under the table
     */
    static QList<PaperPage> pages(const QTableWidget &table, const QString &title, const QList<double> &shares, const QStringList &below, bool onLetter);
    /** Draws such a page with its upper left corner at 0, 0. */
    static void draw(QPainter &painter, const Page &page, double perMm);
};
