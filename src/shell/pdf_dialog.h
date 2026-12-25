/**
 * @file
 * The options of a PDF of the drawing sheets, DLG-EXPORT-03 (R-XCH-009).
 */
#pragma once

#include "apart_reader.h"

#include <QDialog>
#include <QJsonObject>
#include <QList>
#include <QSize>
#include <QString>

#include <functional>

class PagePreview;
class Project;
class QLabel;
class QPushButton;
class QRadioButton;
class QWidget;
class Settings;
class SteadyScrollArea;

/**
 * Shows the pages of the PDF as they will be printed (E2), of all sheets or of the one that was open (E1), and writes the file (E4).
 * It reads the sheets beside the window, one after the other; Export PDF waits for them. Without a sheet it offers a new one (S1);
 * dimensions that lost their edge are left out of the file, and it says how many (S2). What follows a closed dialog, a new sheet or a
 * dimension to look at, is up to whoever opened it.
 */
class PdfDialog : public QDialog {
    Q_OBJECT
public:
    /** What the dialog has others do; tests put their own here. */
    struct Work {
        /** The file to write, suggested as it is; empty is Cancel. */
        std::function<QString(QWidget &over, const QString &suggested)> askFile;
    };
    /** The file dialog of the system. */
    static Work systemWork();

    /** A dimension of a sheet. */
    struct Dimension {
        QString sheet, id;
    };

    /**
     * @param project of the sheets; it must live longer, as the settings
     * @param open the sheet that is open in Drawing, for "This sheet"; the first when it is empty
     */
    PdfDialog(Project &project, Settings &settings, const QString &open, Work work = systemWork(), QWidget *parent = nullptr);

    /** The file that was written; empty until one is. */
    const QString &written() const { return m_written; }
    /** Whether "New drawing" closed the dialog. */
    bool wantsNewSheet() const { return m_wantsNewSheet; }
    /** The dimension that "Show me" closed the dialog for; without an ID otherwise. */
    const Dimension &toShow() const { return m_toShow; }
    /** Whether a sheet is still being read. */
    bool isReading() const { return m_reading.isRunning(); }
    /** The page that is shown, from 0. */
    int page() const { return m_page; }
    /** What screen readers were told last, for tests. */
    const QString &said() const { return m_said; }

private:
    /** A sheet of the project. */
    struct Sheet {
        QString id, name;
        QJsonObject read; ///< Its view, empty until it is there.
    };

    QWidget *makeEmpty();
    QWidget *makeSheets();
    QWidget *makePages();
    QWidget *makeNotes();
    QSize wantedSize() const;
    void takeSheets(const QString &open);
    void readNext();
    void take(const QJsonObject &sheet);
    QList<const Sheet *> pages() const;
    void turn(int by);
    void showPage();
    void showNotes();
    void showNote(QWidget &note, const QString &words);
    void showMe();
    void exportFile();

    Project &m_project;
    Settings &m_settings;
    const Work m_work;
    QList<Sheet> m_sheets;
    qsizetype m_open = 0; ///< The one of "This sheet".
    qsizetype m_next = 0; ///< The one that is read, or waits for the model.
    bool m_failed = false; ///< The core could not draw the one that was read last.
    int m_page = 0;
    QString m_written, m_said;
    bool m_wantsNewSheet = false;
    Dimension m_toShow;

    QWidget *m_content = nullptr;
    SteadyScrollArea *m_scroll = nullptr;
    QRadioButton *m_this = nullptr, *m_all = nullptr;
    PagePreview *m_preview = nullptr;
    QPushButton *m_back = nullptr, *m_on = nullptr;
    QLabel *m_number = nullptr, *m_scale = nullptr;
    QWidget *m_review = nullptr;
    QLabel *m_lost = nullptr, *m_problem = nullptr;
    QPushButton *m_export = nullptr;
    ApartReader m_reading; ///< The last member: it goes first.
};
