/**
 * @file
 * Prints pages at true size with the print window of the system.
 */
#pragma once

#include "sheet_pdf.h"

#include <QList>

class QPrinter;
class QString;
class QWidget;

/** Prepares a printer for these pages: their paper, and no margins but those that are drawn. */
void setUpPrinter(QPrinter &printer, const QList<PaperPage> &pages, const QString &title);

/** Draws the pages that the printer is to print, a mm of them as a mm of paper. False when it would not begin. */
bool drawOn(QPrinter &printer, const QList<PaperPage> &pages);

/** Opens the print window of the system over a window and prints what is chosen there. False when the printer refused. */
bool printPages(QWidget &over, const QList<PaperPage> &pages, const QString &title);
