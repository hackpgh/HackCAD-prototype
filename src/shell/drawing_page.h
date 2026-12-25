/**
 * @file
 * The page of the Drawing workspace (SCR-DRAW-01): the list of sheets and the sheet that is open, over the 3D view.
 */
#pragma once

#include "apart_reader.h"

#include <QFrame>
#include <QJsonObject>
#include <QString>

class Project;
class QPointF;
class QLabel;
class QListWidget;
class QPushButton;
class SheetPaper;

/**
 * Lies over the 3D view while Drawing is shown: the sheets of the project on the left (E2), with New sheet, and the open sheet (E1)
 * beside it, or why there is none (S1). The sheet is read beside the window after every change, its hidden lines may take a while
 * on a large part; the paper shows a turning circle meanwhile (S2) and keeps what it showed. A view that is dragged, a cell that is
 * typed in and a sheet that is deleted are commands of the project, which can be undone.
 */
class DrawingPage : public QFrame {
    Q_OBJECT
public:
    /** @param needsWindow the view's picture is drawn by the graphics card into a window of its own */
    DrawingPage(Project &project, QWidget &view, bool needsWindow);

    /** Shows the page over the whole view, with the sheets as they are now, or hides it. */
    void showPage(bool shown);
    /** The ID of the sheet that is open; empty when there is none. */
    QString sheet() const;
    /** How many sheets the project has. */
    int sheetCount() const;
    /** Opens a sheet, by ID. */
    void openSheet(const QString &id);
    /** The open sheet as it is drawn. */
    SheetPaper &paper() const { return *m_paper; }
    /** Whether the open sheet is being read. */
    bool isReading() const { return m_reading.isRunning(); }
    /** Sends a command about the open sheet with these arguments, and today's date; false when the project refused it. */
    bool send(const QString &type, QJsonObject args);
    /** A dimension as it is drawn with its label at a point of the paper, for what has `measured` and `place`; empty when the core is busy. */
    QJsonObject dimensionAt(const QJsonObject &measured, const QPointF &at) const;

signals:
    /** New sheet was clicked. */
    void newSheetWanted();
    /** Another sheet was opened or read, or the sheets changed. */
    void shownChanged();
    /** The open sheet was read again. */
    void sheetRead();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWidget *makeList();
    void showSheets();
    void read();
    void showRead(const QJsonObject &sheet);
    void deleteSheet(const QString &id);

    Project &m_project;
    QListWidget *m_list = nullptr;
    QPushButton *m_new = nullptr;
    QLabel *m_empty = nullptr;
    SheetPaper *m_paper = nullptr;
    ApartReader m_reading; ///< Last, so that its thread ends before the rest goes.
};
