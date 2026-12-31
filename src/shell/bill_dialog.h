/**
 * @file
 * The bill of materials, SCR-ASM-03 (R-ASM-010).
 */
#pragma once

#include "apart_reader.h"
#include "bill_pages.h"
#include "file_saving.h"
#include "sheet_pdf.h"

#include <QDialog>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <functional>

class Project;
class QLabel;
class QPushButton;
class QRadioButton;
class QVBoxLayout;
class QWidget;
class Settings;
class SteadyScrollArea;

/**
 * Lists what is made and what is bought for the project, one real table for each process, so that a screen reader can move in it (A1).
 * It prints the list, saves it as a PDF or as a table for a spreadsheet (E5), and follows the project while it is open.
 */
class BillDialog : public QDialog {
    Q_OBJECT
public:
    /** What the dialog has others do; tests put their own here. */
    struct Work {
        FileSaving::AskFile askPdf, askTable;
        /** Opens the print window and prints; false when the printer refused. */
        std::function<bool(QWidget &over, const QList<PaperPage> &pages, const QString &title)> print;
    };
    /** The file dialogs and the print window of the system. */
    static Work systemWork();

    /** The project must live longer, as the settings. */
    BillDialog(Project &project, Settings &settings, Work work = systemWork(), QWidget *parent = nullptr);

    /** Whether the list, or the file for a spreadsheet, is still being made. */
    bool isReading() const { return m_reading.isRunning() || m_table.isRunning(); }
    /** The pages as they would be printed now. */
    const QList<PaperPage> &pages() const { return m_pages; }

private:
    QLayout *makeButtons();
    QSize wantedSize() const;
    void read();
    void take(const QJsonObject &made);
    void lay();
    void showGroups();
    QWidget *makeTable(const BillPages::Table &table, const QString &screenPart);
    void showButtons();
    void say(const QString &words, bool isWrong = true);
    void sayWritten(const FileSaving::Result &saved);
    void saveTable(const QJsonObject &made);

    Project &m_project;
    Settings &m_settings;
    const Work m_work;
    QJsonObject m_made; ///< The core's view `parts_list`; empty until it is there.
    QList<BillPages::Group> m_groups;
    QStringList m_notes;
    QList<PaperPage> m_pages;
    bool m_isLate = true; ///< The project changed after this list was made.

    QWidget *m_content = nullptr;
    QVBoxLayout *m_tables = nullptr; ///< What is made anew with each list.
    SteadyScrollArea *m_scroll = nullptr;
    QLabel *m_name = nullptr, *m_count = nullptr, *m_said = nullptr;
    QRadioButton *m_letter = nullptr;
    QPushButton *m_print = nullptr, *m_pdf = nullptr, *m_csv = nullptr;
    ApartReader m_reading, m_table; ///< The last members: they go first.
};
