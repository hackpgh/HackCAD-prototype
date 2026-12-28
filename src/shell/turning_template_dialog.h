/**
 * @file
 * The full-size template of a turned part, DLG-WOOD-02 (R-WOOD-014).
 */
#pragma once

#include "apart_reader.h"
#include "file_saving.h"
#include "sheet_pdf.h"

#include <QDialog>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <functional>

class PagePreview;
class Project;
class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;
class QWidget;
class Settings;
class SteadyScrollArea;

/**
 * Shows the pages of the template side by side (E4) with the table of the stations (E3), on the paper that is chosen (E2), always at 1:1
 * (E1). It prints them or saves them as a PDF (E5), both the same drawing. Before the print window of the system opens, a reminder
 * asks for Actual size, every time (S1): a template that the printer fits to the page makes the wrong leg.
 */
class TurningTemplateDialog : public QDialog {
    Q_OBJECT
public:
    /** What the dialog has others do; tests put their own here. */
    struct Work {
        FileSaving::AskFile askFile;
        /** Opens the print window and prints; false when the printer refused. */
        std::function<bool(QWidget &over, const QList<PaperPage> &pages, const QString &title)> print;
    };
    /** The file dialog and the print window of the system. */
    static Work systemWork();

    /** @param body the turned part. The project must live longer, as the settings */
    TurningTemplateDialog(Project &project, Settings &settings, const QString &body, Work work = systemWork(), QWidget *parent = nullptr);

    /** Whether the template is still being made. */
    bool isReading() const { return m_reading.isRunning(); }
    /** The file that was written last; empty until one is. */
    const QString &written() const { return m_written; }

private:
    QWidget *makeChoices();
    QWidget *makePages();
    void read();
    void take(const QJsonObject &made);
    void showStations(const QJsonObject &made);
    void showButtons();
    void say(const QString &words);
    void print();
    void savePdf();
    QString titleOfPages() const;

    Project &m_project;
    Settings &m_settings;
    const QString m_body;
    const Work m_work;
    QJsonObject m_made; ///< The core's view `turning_template`; empty until it is there.
    QList<PaperPage> m_pages;
    QString m_written;

    QWidget *m_content = nullptr;
    SteadyScrollArea *m_scroll = nullptr;
    QComboBox *m_paper = nullptr;
    QLabel *m_count = nullptr, *m_problem = nullptr;
    PagePreview *m_preview = nullptr;
    QTableWidget *m_stations = nullptr;
    QPushButton *m_save = nullptr, *m_print = nullptr;
    ApartReader m_reading; ///< The last member: it goes first.
};
