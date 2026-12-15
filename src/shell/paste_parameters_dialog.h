/**
 * @file
 * What the app shows before it adds a set of parameters from another project.
 */
#pragma once

#include "project.h"

#include <QDialog>
#include <QJsonObject>
#include <QList>
#include <QString>

class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;
class QWidget;
class ShortLabel;

/** The dialog "Paste a parameter set", DLG-PARAM-03. It asks what to do with each name that the project has with another value. */
class PasteParametersDialog : public QDialog {
    Q_OBJECT
public:
    /** Shows the set in a text that the view `parameter_paste` can read. */
    PasteParametersDialog(Project &project, const QString &text, QWidget *parent = nullptr);

private:
    /** The choice for a name that the project has with another value. */
    struct Clash {
        QString name;
        QButtonGroup *choice;
        QLineEdit *newName;
    };

    QWidget *makeRows(const QJsonObject &set);
    QWidget *makeClash(const QJsonObject &row);
    QJsonObject arguments() const;
    void showRest();
    void paste();

    Project &m_project;
    QString m_text;
    QList<Clash> m_clashes;
    QLineEdit *m_group;
    QLabel *m_rest, *m_problem;
    QPushButton *m_add;
};

/**
 * Adds a set of parameters as the member answers the dialog, in one step.
 * @param text what is on the clipboard
 * @param problem why there was nothing to ask; empty when the dialog was shown
 * @return whether they were added
 */
bool pasteParameters(Project &project, const QString &text, QString *problem, QWidget *parent = nullptr);
