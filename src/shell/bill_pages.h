/**
 * @file
 * The bill of materials as tables, and as the pages that are printed and saved (SCR-ASM-03, R-ASM-010).
 */
#pragma once

#include "sheet_pdf.h"

#include <QCoreApplication>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

/** What the window and the paper show of the core's view `parts_list`: one table for each way of making or buying. */
class BillPages {
    Q_DECLARE_TR_FUNCTIONS(BillPages)
public:
    /** A table, or nothing while it has no rows. */
    struct Table {
        QString process; ///< Its chip; empty for the cut list and for what is bought by length.
        QString title;
        QStringList heads;
        QList<double> shares; ///< Of the width for each column.
        QList<QStringList> rows;
        int names = 1; ///< The column with the names, over which the paper writes the title.
    };
    /** A group, with what stands beside it. */
    struct Group {
        Table table, beside;
    };

    /** The groups that have rows, in the order in which a member reads them. */
    static QList<Group> groups(const QJsonObject &partsList);
    /** What a member has to know before buying: what is not counted, and what has no size. */
    static QStringList notes(const QJsonObject &partsList);
    /** The pages, all of 9 pt; a group that goes on has its headings again (R-ASM-010 C5, C6). None for no groups. */
    static QList<PaperPage> pages(const QList<Group> &groups, const QStringList &notes, const QString &project, bool onLetter);
};
