/**
 * @file
 * The pages of the setup sheet of a machining job, as far as they are built: how the blank lies and how it is turned (SCR-CAM-04).
 */
#pragma once

#include "cam_job.h"
#include "sheet_pdf.h"

#include <QCoreApplication>
#include <QList>
#include <QString>

/**
 * A page for each setup: the blank from above with its zero and its pins, the steps, the turn in words and in three pictures, and the
 * bits. The turn comes from the core's view `setup_turn`, as in the panel and in the view. It is marked as not ready to run, as there
 * are no files for the machine yet.
 */
class SetupSheet {
    Q_DECLARE_TR_FUNCTIONS(SetupSheet)
public:
    /** @param project its name, @param date as it is written, @param onLetter else A4 */
    static QList<PaperPage> pages(const CamJob &job, const QString &project, const QString &date, bool onLetter);
    /** What to do in a setup, in order; the turn of the blank is one of the steps. */
    static QStringList steps(const CamJob &job, qsizetype setup);
};
