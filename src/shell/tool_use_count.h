/**
 * @file
 * Counts how often the member used each tool with success, for hints that fade (R-TYPE-014).
 */
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

#include <utility>
#include <vector>

class Project;
class Settings;
class ToolRegister;

/**
 * A use is a tool that was started and changed the project, however many steps it made; undoing them as the next action takes the
 * use back, and redoing them brings it back (R-TYPE-014 C1). The counts belong to the member and are in no project file. Eccentric
 * spacers and the belt of an idler have a count of their own, for the hints with a picture (R-APP-023).
 */
class ToolUseCounter : public QObject {
    Q_OBJECT
public:
    /** All must live longer. */
    ToolUseCounter(Project &project, Settings &settings, ToolRegister &tools, QObject *parent);

    /** How often the tool had been used when it was started, or less after a reset: what its hint goes by until it ends. */
    int usesAtStart() const;

private:
    /** What the last use was, as long as nothing else was done. */
    struct Use {
        int start = 0;
        QStringList keys;
        int steps = 0, undone = 0;
        QString group;
    };
    void begin();
    void take(const QByteArray &command, const QString &tool, int start);
    void count(int by);

    Settings &m_settings;
    ToolRegister &m_tools;
    std::vector<std::pair<QString, int>> m_running; ///< The tool and the start of each command that is being done.
    Use m_last;
    int m_start = 0, m_usesAtStart = 0;
};
