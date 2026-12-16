/**
 * @file
 * What a value says when the pointer rests on it.
 */
#pragma once

#include "parameters.h"

#include <QFrame>
#include <QPointer>
#include <QRect>
#include <QTimer>

class Project;
class QLabel;
class QMenu;
class QVBoxLayout;

/** The uses of one name. */
struct UsesOf {
    QString name;
    QList<ParameterShown::Use> uses;
};

/**
 * The uses of the parameters in a formula, without the place that has it.
 * @param owner the ID of the parameter or feature that has the formula
 * @param field its field there; every field when empty
 */
QList<UsesOf> otherUses(const Project &project, const QString &formula, const QString &owner, const QString &field = {});

/** Fills a menu with places; choosing one shows it. Says so when there is none. */
void fillWithUses(QMenu &menu, Project &project, const QList<UsesOf> &all);

/**
 * The popup of a value, SCR-PARAM-02.E5 and SCR-PARAM-01.E10: the value in the other unit, and where else its parameters are used.
 * A click on a place shows it. It comes when the pointer has rested for half a second, and stays while the pointer is in it.
 */
class UsesPopup : public QFrame {
    Q_OBJECT
public:
    /** A popup of a widget, which must not live longer than the project. */
    UsesPopup(Project &project, QWidget &parent);

    /**
     * What it says from now on: some lines, and the uses of some names.
     * @param others whether it stands beside one of the uses and lists the other ones
     */
    void fill(const QString &lines, const QList<UsesOf> &all, bool others = true);
    /** Whether there is nothing to say. */
    bool isEmpty() const { return m_empty; }
    /** Shows it below a place on the screen, or above it. */
    void showAt(const QRect &place);

    /** The pointer rests on the value: wanted() comes in half a second. */
    void begin();
    /** The pointer left the value: the popup goes, unless the pointer went into it. */
    void leave();
    /** Hides it at once, and nothing comes any more. */
    void stop();

signals:
    /** The pointer has rested long enough: fill it and show it. */
    void wanted();

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    Project &m_project;
    QLabel *m_lines;
    QVBoxLayout *m_layout;
    QPointer<QWidget> m_uses;
    QTimer m_rest, m_away;
    bool m_empty = true;
};
