/**
 * @file
 * Drawing sheets as a PDF file (R-XCH-009): one page per sheet, at true size, drawn by Qt's own PDF writer as lines and text.
 */
#pragma once

#include <QByteArray>
#include <QList>

class QJsonObject;
class QString;

/**
 * The bytes of a PDF with a page per sheet, in this order, each page as large as its sheet and every line at the sheet's scale.
 *
 * The text can be searched, its fonts are in the file, and the file asks print dialogs for actual size. The same sheets give the same
 * bytes: the file does not say when it was made, and its ID comes from what is in it.
 * @param sheets the core's view `sheet` of each, read with `exported`; at least one
 * @param title for the reader's window, such as the name of the project
 */
QByteArray sheetsToPdf(const QList<QJsonObject> &sheets, const QString &title);
