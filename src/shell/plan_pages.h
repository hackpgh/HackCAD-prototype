/**
 * @file
 * How the printed plans are drawn, the same in the preview, in the PDF and on a printer (R-WOOD-019).
 */
#pragma once

#include "sheet_pdf.h"

#include <QCoreApplication>
#include <QList>
#include <QString>

class QJsonObject;

/** The pages of the core's view `plan_set`, with their words. */
class PlanPages {
    Q_DECLARE_TR_FUNCTIONS(PlanPages)
public:
    /** Every page in its order. It may be drawn on any thread. @param project the name for the pages that have no title block */
    static QList<PaperPage> of(const QJsonObject &plans, const QString &project);
    /** The name of the PDF for readers: "Bookshelf plans". */
    static QString title(const QString &project);
};
