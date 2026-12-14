/**
 * @file
 * The choices for the app.
 */
#pragma once

#include "project_types.h"
#include "settings.h"

#include <QDialog>

class QLabel;
class QLineEdit;
class QListWidget;
class QStackedWidget;

/** The settings, DLG-SHELL-03, of which the pages "Navigation" and "Files" are built. A choice applies at once. */
class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    /** Shows the settings, and how reading the space folder went. Reads that folder again. Both must live longer. */
    SettingsDialog(Settings &settings, ProjectTypes &types, QWidget *parent = nullptr);

private:
    void addPage(QLatin1StringView clause, const QString &title, QWidget &page);
    QWidget *navigationPage();
    QWidget *filesPage();
    void chooseFolder();
    void showFolder();

    Settings &m_settings;
    ProjectTypes &m_types;
    QListWidget *m_list;
    QStackedWidget *m_pages;
    QLineEdit *m_folder = nullptr;
    QLabel *m_unreachable = nullptr, *m_faulty = nullptr;
};
