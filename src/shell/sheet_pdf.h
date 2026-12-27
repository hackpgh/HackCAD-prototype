/**
 * @file
 * Drawing sheets (R-XCH-009) and other pages at true size as a PDF file, drawn by Qt's own PDF writer as lines and text.
 */
#pragma once

#include <QByteArray>
#include <QList>
#include <QSizeF>
#include <QString>

#include <functional>

class QJsonObject;
class QPainter;

/** A page of a PDF, which the preview and a printer draw as well, so that all three are the same. */
struct PaperPage {
    QSizeF size;  ///< In mm.
    QString name; ///< Of the paper, such as `Letter`.
    /** Draws it with its upper left corner at 0, 0. @param perMm how many steps of the painter a mm of paper takes */
    std::function<void(QPainter &painter, double perMm)> draw;
};

/** The page of a sheet, from the core's view `sheet`, read with `exported`. */
PaperPage pageOf(const QJsonObject &sheet);

/**
 * The bytes of a PDF with these pages, in this order, each as large as it says and every line where it is drawn.
 *
 * The text can be searched, its fonts are in the file, and the file asks print dialogs for actual size. The same pages give the same
 * bytes: the file does not say when it was made, and its ID comes from what is in it.
 * @param pages at least one
 * @param title for the reader's window, such as the name of the project
 */
QByteArray pagesToPdf(const QList<PaperPage> &pages, const QString &title);

/** The same with a page per sheet. */
QByteArray sheetsToPdf(const QList<QJsonObject> &sheets, const QString &title);
