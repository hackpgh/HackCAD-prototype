#pragma once

/**
 * @file
 * Which sheets a set of printed plans has, on which paper and in which order, and its PDF (DLG-WOOD-03, R-WOOD-019).
 */

#include "apart_reader.h"
#include "file_saving.h"
#include "latest_job.h"
#include "sheet_pdf.h"

#include <QByteArray>
#include <QDialog>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

class PlanThumbnails;
class Project;
class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QVBoxLayout;
class QWidget;
class Settings;
class SteadyScrollArea;

/**
 * Lists the sheets (E1) and the templates at full size (E3) with their pages, and shows the pages small (E4) on the paper that is
 * chosen (E2). The pages come from the model as it is and are made beside the window. The choice belongs to the project once the PDF is
 * saved (E5); Cancel leaves everything as it was.
 */
class PlanSetDialog : public QDialog {
    Q_OBJECT
public:
    /** The project must live longer, as the settings. @param askFile asks where to save the PDF; tests put their own here */
    PlanSetDialog(Project &project, Settings &settings, FileSaving::AskFile askFile = &FileSaving::askSystem, QWidget *parent = nullptr);

    /** Ticks a sheet as soon as the sheets are known, whatever the project has kept. */
    void want(const QString &sheet) { m_wanted = sheet; }
    /** Whether the pages or the PDF are still being made. */
    bool isWorking() const;
    /** The file that was written; empty until one is. */
    const QString &written() const { return m_written; }

signals:
    /** Test fit is wanted, to see what does not fit; the dialog is closed then. */
    void testFitWanted();

private:
    /** The pages of a PDF and its title. */
    struct Set {
        QList<PaperPage> pages;
        QString title;
    };
    /** A sheet that can be chosen. */
    struct Line {
        QString sheet;
        QWidget *row;
        QCheckBox *tick;
        QLabel *pages;
    };

    QWidget *makeChoices();
    QWidget *makePreview();
    QWidget *makeWarning();
    void read();
    void take(const QJsonObject &plans);
    void showSheets();
    void showPages(const QJsonObject &plans);
    void showWarning(int places);
    void showUnfinished(const QStringList &names);
    void showState();
    void choose(const QString &sheet, bool isChosen);
    void move(const QString &sheet, const QString &before);
    void say(const QString &words);
    QSize wantedSize() const;
    void makeRoom();
    void makePdf();
    void save(const Set &set, const QByteArray &pdf);
    QJsonObject choice() const;

    Project &m_project;
    Settings &m_settings;
    const FileSaving::AskFile m_askFile;
    QList<QJsonObject> m_sheets; ///< Of the core's view `plan_set`, in the order that is chosen.
    QJsonObject m_kept;          ///< The choice that the project has.
    QString m_nothing;           ///< Why there is nothing to print; empty when there is.
    QList<PaperPage> m_pages;
    QString m_written;
    QString m_wanted; ///< A sheet to tick once the sheets are known.
    bool m_isCurrent = false; ///< Whether the pages are those of the choice.

    QWidget *m_content = nullptr;
    SteadyScrollArea *m_scroll = nullptr;
    QList<Line> m_lines;
    QVBoxLayout *m_sheetRows = nullptr, *m_templateRows = nullptr;
    QWidget *m_templates = nullptr, *m_warning = nullptr;
    QComboBox *m_paper = nullptr;
    QLabel *m_count = nullptr, *m_unfit = nullptr, *m_unfinished = nullptr, *m_problem = nullptr;
    PlanThumbnails *m_preview = nullptr;
    QPushButton *m_export = nullptr;
    LatestJob<Set, QByteArray> m_writing;
    ApartReader m_reading; ///< The last members: they go first.
};
