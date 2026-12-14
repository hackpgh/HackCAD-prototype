/**
 * @file
 * Changing the type and the tool sets of a project.
 */
#pragma once

#include "project.h"
#include "project_types.h"

#include <QDialog>
#include <QList>
#include <QString>
#include <QStringList>

class QCheckBox;
class QLabel;
class ShortLabel;

/**
 * Gives a project another type and other tool sets, in one step that can be undone; nothing else in it changes. Sets that the
 * type has anyway are left out. Nothing happens when that is what the project has.
 */
void changeType(Project &project, const ProjectTypes &types, const QString &type, const QStringList &toolSets);

/** The project type and the tool sets, DLG-SHELL-01. "Apply" changes the project. */
class TypeDialog : public QDialog {
    Q_OBJECT
public:
    /** Shows what a project has. Both must live longer. */
    TypeDialog(Project &project, const ProjectTypes &types, QWidget *parent = nullptr);

private:
    struct Row {
        QString id, summary;
        QWidget *widget;
        QCheckBox *choice;
        ShortLabel *text;
        QWidget *lock;
        QLabel *locked;
        QWidget *line; ///< Between this row and the one above.
    };

    QWidget *makeTypes();
    QWidget *makeToolSets();
    void choose(const QString &type);
    void showRows();

    Project &m_project;
    const ProjectTypes &m_types;
    QString m_type;     ///< The chosen type.
    QStringList m_sets; ///< Those that are chosen, also while the type has them anyway.
    QList<Row> m_rows;
};
