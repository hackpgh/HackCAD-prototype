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
    /** Shows the set that the view `parameter_paste` reads from `source`: `{"text": …}` for a copied set, `{"set": …}` for a built-in one. */
    PasteParametersDialog(Project &project, const QJsonObject &source, QWidget *parent = nullptr);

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
    QJsonObject m_source;
    QList<Clash> m_clashes;
    QLineEdit *m_group;
    QLabel *m_rest, *m_problem;
    QPushButton *m_add;
};

/**
 * Adds a set of parameters as the member answers the dialog, in one step.
 * @param source where the set comes from, as PasteParametersDialog takes it
 * @param problem why there was nothing to ask; empty when the dialog was shown
 * @return whether they were added
 */
bool pasteParameters(Project &project, const QJsonObject &source, QString *problem, QWidget *parent = nullptr);
/** The same for a set copied as text, what is on the clipboard. */
inline bool pasteParameters(Project &project, const QString &text, QString *problem, QWidget *parent = nullptr) {
    return pasteParameters(project, QJsonObject{{QStringLiteral("text"), text}}, problem, parent);
}
