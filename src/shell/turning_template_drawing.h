/**
 * @file
 * How the template of a turned part is drawn, the same in the preview, in a PDF and on a printer (R-WOOD-014).
 */
#pragma once

#include "sheet_pdf.h"

#include <QCoreApplication>
#include <QList>
#include <QStringList>

class QJsonObject;

/** The pages of the core's view `turning_template`, with their words. */
class TurningTemplateDrawing {
    Q_DECLARE_TR_FUNCTIONS(TurningTemplateDrawing)
public:
    /** A page for each of the template. */
    static QList<PaperPage> pages(const QJsonObject &made);
    /** The heading of the table: the station, how far it is from the top, and its diameter, with the unit of both. */
    static QStringList heading(const QJsonObject &made);
    /** The row of a station, counted from 0. */
    static QStringList row(const QJsonObject &made, qsizetype station);
};
