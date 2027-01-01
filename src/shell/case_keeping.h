/**
 * @file
 * Keeps the parts of a board and the openings of its case lined up after changes elsewhere (R-ELEC-029 C4).
 */
#pragma once

#include "apart_reader.h"

#include <QObject>

#include <functional>

class Project;

/**
 * Asks the core after each change, beside the window, whether a part that takes its place from the case, or an opening that takes its place from a
 * part, is behind, and has it moved then. That joins the step of undo before it. While something can be redone it does nothing, so that an undo is
 * never taken back.
 */
class CaseKeeping : public QObject {
    Q_OBJECT
public:
    /** The project must live longer; `mayChange` says whether nobody is busy with what it would move. */
    CaseKeeping(Project &project, std::function<bool()> mayChange, QObject *parent = nullptr);

    /** Whether it is still looking. */
    bool isRunning() const { return m_upkeep.isRunning(); }
    /** Looks again, as when somebody is no longer busy. */
    void look();

private:
    bool canLook() const;
    void keep(const QJsonObject &answer);

    Project &m_project;
    std::function<bool()> m_mayChange;
    int m_inARow = 0;         ///< How often it moved something since the last change of the member.
    bool m_isSettling = false;
    ApartReader m_upkeep; ///< Last, so that it ends first.
};
