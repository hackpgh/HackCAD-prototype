/**
 * @file
 * The choices for the app.
 */
#pragma once

#include "project_types.h"
#include "search_index.h"
#include "settings.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QStackedWidget;
class TesterReports;

/**
 * The settings, DLG-SHELL-03, of which the pages "Appearance", "Navigation", "Learning", "Files", "Tester reports", "Network" and "Tool library" are built. A choice applies
 * at once.
 */
class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    /**
     * Shows the settings, and how reading the space folder went. Reads that folder again. With the reports of testers, it has
     * their page too. All must live longer.
     */
    SettingsDialog(Settings &settings, ProjectTypes &types, QWidget *parent = nullptr, TesterReports *reports = nullptr);

    /** Goes to the page of a control, by its object name, and gives it the focus. */
    void showSetting(const QString &control);
    /** The settings for the command search; their IDs are the object names of the controls. */
    static QList<SearchEntry> searchEntries();

private:
    /** A folder to choose: its field, the line about a problem, and what they show. */
    struct FolderRow {
        QLineEdit *field;
        QLabel *problem;
    };

    void addPage(QLatin1StringView clause, const QString &title, QWidget &page);
    QWidget *appearancePage();
    QWidget *languageChoice();
    QWidget *navigationPage();
    QWidget *learningPage();
    QWidget *filesPage();
    QWidget *networkPage();
    QWidget *toolsPage();
    FolderRow addFolder(class QFormLayout &form, const QString &title, const char *name, QString (*folder)(const Settings &),
                        void (Settings::*choose)(const QString &));
    void showFolder();
    QWidget *approvalChoice();
    void showProfileFolder();
    void showApproval();

    Settings &m_settings;
    ProjectTypes &m_types;
    QListWidget *m_list;
    QStackedWidget *m_pages;
    QComboBox *m_language = nullptr;
    QLabel *m_languageShare = nullptr;
    FolderRow m_space{}, m_profile{};
    QLabel *m_faulty = nullptr;
    QCheckBox *m_ask = nullptr;
    QLabel *m_askRefusal = nullptr;
    bool m_askWanted = false; ///< showSetting() asked for "Ask for approval", which cannot have the focus yet.
};
