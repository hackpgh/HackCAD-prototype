/**
 * @file
 * Follows the files of the boards that are linked from KiCad: reads one again when it changes, and knows how each stands (R-ELEC-021).
 */
#pragma once

#include "import_reader.h"
#include "latest_job.h"

#include <QFileSystemWatcher>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QTimer>

#include <functional>

class Project;

/** How the file of a linked board stands against what the project has of it. */
enum class LinkState {
    Reading,    ///< It is looked at for the first time, or because somebody asked.
    UpToDate,
    Newer,      ///< It has something else than the board, as a reload was undone.
    Missing,
    Unreadable, ///< It changed, and can't be read.
    Away,       ///< It lies on another computer than the project, and was not touched.
};

/** A linked board of the project. */
struct LinkedBoard {
    /** What the banner says of it, until it is dismissed or over. */
    enum class Notice { None, Reloaded, Missing, Unreadable, Away };

    QString layout, part; ///< The IDs of the board and of its part.
    QString name;         ///< Of the part.
    QString file, path;
    QString hash;         ///< SHA-256 of the file when it was read for the project.
    QString saved;        ///< When that file was saved, as `2026-12-31T14:32:05`.
    QJsonArray changes;   ///< What the last reload changed, as the view `linked_boards` has it.
    LinkState state = LinkState::Reading;
    Notice notice = Notice::None;
    QString problem; ///< Why it can't be read, as the core says it.
};

/**
 * Whether a path leads to another computer, and not to the one that the project is on: the file of a project can name any, and looking
 * there tells that computer who opened it, so it is done only when somebody asks.
 */
bool isAway(const QString &path, const QString &project);

/**
 * Watches the files while the project is open, and looks at them when it is opened. A look compares the SHA-256 and reads the file in a
 * process of its own when that is another one; the board changes with one command, which Undo takes back. Undo never starts a reload.
 */
class LinkedBoards : public QObject {
    Q_OBJECT
public:
    using Read = std::function<BoardRead(const QString &path, const ImportProgress &progress)>;

    /**
     * @param isHeld whether a change must wait, as an open tool takes back its own steps when it is cancelled. The file is read all the same.
     */
    LinkedBoards(Project &project, std::function<bool()> isHeld, QObject *parent);

    /** Reads files in this way instead of in another process, for tests. */
    void setRead(Read read) { m_read = std::move(read); }

    const QList<LinkedBoard> &all() const { return m_boards; }
    /** Null when it is no linked board. */
    const LinkedBoard *find(const QString &layout) const;
    /** Whether a file is looked at, or will be in a moment. */
    bool isBusy() const;

    /** Links a file as a new board; linked() or refused() follows, unless stopLinking() comes first. */
    void link(const QString &path);
    void stopLinking() { m_link.cancel(); }
    /** Reads the file of a board now, or another one that takes its place. */
    void reload(const QString &layout, const QString &path = {});
    /** Takes the notice of a board away. */
    void dismiss(const QString &layout);

signals:
    /** The boards, or how one of them stands. */
    void changed();
    void linked(const QString &layout);
    void refused(const QString &problem);

private:
    /** When a file was changed and how large it is: a folder in which much happens needs no more than this. */
    struct Stamp {
        qint64 time = -1, size = -1;
        bool operator==(const Stamp &) const = default;
    };
    /** What is kept of a file beside what the windows show. */
    struct Followed {
        QString seen; ///< SHA-256 of the file when it was looked at last; empty before that.
        Stamp stamp;
        QString problem;
        bool isMissing = false, isAway = false, isAsked = false;
    };
    struct Look {
        int project;
        QString layout, path, known, seen;
        Stamp stamp;
        bool isAsked;
        Read read;
    };
    struct Seen {
        bool isMissing = false;
        bool isSame = false; ///< Nothing was read, as there is nothing new.
        Stamp stamp;
        QString hash;
        BoardRead board;
    };
    struct Ask {
        int project;
        QString path;
        Read read;
    };
    struct Due {
        QString layout, path;
        bool isAsked = false;
        bool isSure = false; ///< The file itself changed, so that its time is not looked at.
    };

    static Seen look(const Look &look, const JobToken &token);
    void begin();
    void follow(bool isOpened);
    void watch();
    void expect(const Due &due);
    void next();
    void take(const Look &look, const Seen &seen);
    void apply(const Look &look, const Seen &seen);
    void applyWaiting();
    void tell();
    LinkedBoard *at(const QString &layout);

    Project &m_project;
    std::function<bool()> m_isHeld;
    Read m_read;
    int m_number = 0; ///< Of the project that is open.
    QList<LinkedBoard> m_boards;
    QHash<QString, Followed> m_followed; ///< By layout.
    QFileSystemWatcher m_watcher;
    QTimer m_settle; ///< Until a file has stopped changing.
    QTimer m_wait;   ///< Until an open tool is done.
    QList<Due> m_due, m_queue;
    QHash<QString, std::pair<Look, Seen>> m_waiting; ///< Read, but held.
    LatestJob<Ask, BoardRead> m_link;
    LatestJob<Look, Seen> m_look; ///< Last, as they deliver to what is above.
};
