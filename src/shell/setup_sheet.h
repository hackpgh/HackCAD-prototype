/**
 * @file
 * The pages of the setup sheet of a machining job (R-CAM-028, SCR-CAM-04).
 */
#pragma once

#include "cam_job.h"
#include "post_report.h"
#include "sheet_pdf.h"

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>

/**
 * What somebody at the machine needs to run the files of a job: how the blank lies, where the zero is, how the blank is turned, the
 * steps with the files, the bits and the safety check. The files, the bits and the free space are what the core says of the files, so
 * that the sheet cannot say anything else than they do. Without files it says NOT READY TO RUN.
 */
class SetupSheet {
    Q_DECLARE_TR_FUNCTIONS(SetupSheet)
public:
    /** What the sheet belongs to. */
    struct Run {
        QString project, date;  ///< The name of the project; the date as it is written.
        PostReport report;      ///< Without a state while the job is still checked.
        QStringList saved;      ///< The names of the files as they were saved; empty while they were not.

        bool isReady() const { return report.canPost(); }
    };
    /** @param onLetter else A4. Small pictures are taken when only these get it onto one page. */
    static QList<PaperPage> pages(const CamJob &job, const Run &run, bool onLetter);
    /** What to do in a setup, in order; the turn of the blank is one of the steps. */
    static QStringList steps(const CamJob &job, qsizetype setup, const Run &run);
    /** The lines of the safety check. */
    static QStringList checks(const PostReport &report);
    /** More of them for a job that mills copper; empty for any other. */
    static QStringList boardChecks(const CamJob &job);
    /** How much room the bit needs around the zero of a setup; empty while it is not known. */
    static QString freeSpace(const PostReport &report, const QString &setup);
};
