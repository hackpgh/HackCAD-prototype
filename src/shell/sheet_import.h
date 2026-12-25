/**
 * @file
 * Import model dims of a drawing sheet (SCR-DRAW-01 I6, R-DRW-005).
 */
#pragma once

#include "apart_reader.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>

class DrawingPage;
class Project;

/**
 * Places the sizes that make the drawn parts on the open sheet. The core plans where they go, beside the window, as it looks for room
 * among all lines; the plan is then one command, so that one undo takes them all away (C7). A change of the project in between
 * plans again. What found no place is kept as a list until another sheet is open or the next import (C6).
 */
class SheetImport : public QObject {
    Q_OBJECT
public:
    SheetImport(Project &project, DrawingPage &page);

    /** Plans the sizes of the open sheet and places them. */
    void start();
    /** Nothing is placed any more, and the list and the message are gone. */
    void clear();
    /** Whether the plan is being made. */
    bool isRunning() const { return m_on; }
    /** What the import did, for the hint bar; empty when there is nothing to say. */
    const QString &message() const { return m_message; }
    /** The message was read: something else is done now. */
    void forgetMessage() { m_message.clear(); }
    /** The sizes that found no place on the open sheet, each with its reason, as text for the properties; empty when there are none. */
    QString unplaced() const;

signals:
    /** isRunning(), message() or unplaced() is different. */
    void changed();

private:
    void plan();
    void take(const QJsonObject &plan);

    Project &m_project;
    DrawingPage &m_page;
    bool m_on = false;
    QString m_sheet, m_message;
    QJsonArray m_unplaced;
    ApartReader m_planning; ///< Last, so that its thread ends before the rest goes.
};
