/**
 * @file
 * What the app asks before it deletes a parameter that is in use.
 */
#pragma once

#include "parameters.h"
#include "project.h"

#include <QDialog>

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QRadioButton;
class QToolButton;
class Selection;

/** The dialog "Delete a parameter in use", DLG-PARAM-02. */
class DeleteParameterDialog : public QDialog {
    Q_OBJECT
public:
    /**
     * Asks what shall replace a parameter.
     * @param selection shows the use that is clicked in the list of places
     */
    DeleteParameterDialog(Project &project, Selection &selection, ParameterShown parameter, QWidget *parent = nullptr);

private:
    void showPlaces(bool open);
    void showChoice();
    void replace();

    Project &m_project;
    Selection &m_selection;
    ParameterShown m_parameter;
    QRadioButton *m_value, *m_another;
    QComboBox *m_others;
    QToolButton *m_places;
    QListWidget *m_uses;
    QLabel *m_problem;
    QPushButton *m_replace;
};

/**
 * Deletes a parameter: at once when nothing uses it, otherwise as the member answers the dialog.
 * @return whether it is gone; when it is not and nobody cancelled, Project::problem() says why
 */
bool deleteParameter(Project &project, Selection &selection, const QString &id, QWidget *parent = nullptr);
