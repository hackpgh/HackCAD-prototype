/**
 * @file
 * A board that is linked from KiCad in the properties: how its file stands, what changed last, and its parts (SCR-ELEC-04).
 */
#pragma once

#include "linked_boards.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>
#include <QWidget>

#include <optional>

class LinkChip;
class Project;
class QLabel;
class QListWidget;
class QPushButton;
class WrappedLabel;

/** Shows what the view `board` says of a linked board; there is nothing to edit in it. */
class LinkedPanel : public QWidget {
    Q_OBJECT
public:
    explicit LinkedPanel(Project &project);

    /** Shows a board with `link`, and how its file stands. */
    void showBoard(const QJsonObject &board, const LinkedBoard &state);
    /** Scrolls to the changes and gives them the keys. */
    void revealChanges();

signals:
    void copyWanted();
    void locateWanted();
    void retryWanted();
    /** A change was chosen, by the ID of its item, which is empty when that is gone, and its place. */
    void changeChosen(const QString &id, const std::optional<QPointF> &at);
    /** A part was chosen, by its designator. */
    void partChosen(const QString &part);

private:
    void showState(const LinkedBoard &state);

    Project &m_project;
    QJsonObject m_link;
    QJsonArray m_changed;
    LinkChip *m_chip;
    QLabel *m_file;
    WrappedLabel *m_state, *m_problem, *m_leftOut;
    QPushButton *m_locate, *m_retry, *m_copy;
    QWidget *m_changesBox;
    QListWidget *m_changes, *m_parts;
};
