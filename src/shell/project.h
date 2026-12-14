/**
 * @file
 * The open project as the windows see it.
 */
#pragma once

#include <QDateTime>
#include <QObject>
#include <QString>

#include <cstdint>
#include <functional>
#include <optional>

struct hc_context;

/** Holds the core's document, sends it commands and tells the windows what its events say. */
class Project : public QObject {
    Q_OBJECT
public:
    /** An undo step: the type of its command, and the name of what that worked on, such as "Extrude 1". */
    struct Step {
        QString command, name;
    };

    /** Where recovery data is kept. */
    struct Recovery {
        QString folder;                     ///< Empty to keep none.
        std::function<QDateTime()> clock{}; ///< For tests; the system's when empty.
    };

    /** Whether the project is saved, as the status bar shows it. */
    struct SaveState {
        bool unsaved = false, saving = false;
        QDateTime copied; ///< The last recovery copy; invalid when there is none.
        QString problem;  ///< Why recovery data could not be written; empty when it was.
        bool operator==(const SaveState &) const = default;
    };

    /** A project that was open when HackCAD stopped without closing it. */
    struct Recoverable {
        QString id, name, path; ///< Name and path are empty when it was never saved.
        int changes = 0;
        QDateTime lastChange;
    };

    /** How a project came back. */
    struct Restored {
        int leftOut = 0;      ///< Changes that could not be replayed.
        QDateTime lastChange; ///< The last one that could.
    };

    /** A new, empty project that keeps no recovery data. */
    explicit Project(QObject *parent = nullptr);
    /** A new, empty project. */
    explicit Project(Recovery recovery, QObject *parent = nullptr);
    /** Closes the project without saving, which also deletes its recovery data. */
    ~Project() override;

    /** Runs one command, JSON as in hc_schema.json; false when it was refused. */
    bool execute(const QByteArray &command);

    /** Opens a project file in the place of this project; false when that fails. */
    bool open(const QString &path);
    /** Saves the project to a file; false when that fails. */
    bool save(const QString &path);
    /** Why the last function that gave false did so. */
    const QString &problem() const { return m_problem; }

    /** The projects a crash left behind, the last one changed first. */
    QList<Recoverable> recoverable();
    /** Opens one of them as it was; nothing when that fails. */
    std::optional<Restored> restore(const QString &id);
    /** Deletes what was kept of one of them. */
    bool discard(const QString &id);

    /** What undo would take back, if anything. */
    const std::optional<Step> &undoStep() const { return m_undo; }
    /** What redo would bring back, if anything. */
    const std::optional<Step> &redoStep() const { return m_redo; }
    /** Whether the project is saved. */
    const SaveState &saveState() const { return m_saveState; }
    /** The project file; empty when it was never saved. */
    const QString &path() const { return m_path; }

public slots:
    /** Takes back the last step. */
    void undo();
    /** Brings back the step that was undone last. */
    void redo();
    /** Makes a recovery copy if one is due. A timer calls it every second. */
    void tick();

signals:
    /** The document, or what can be undone, is different. */
    void changed();
    /** saveState() is different. */
    void saveStateChanged();

private:
    bool finish(int status);
    void readEvents();
    void readSaveState();
    void setSaveState(const SaveState &state);

    hc_context *m_context;
    std::function<QDateTime()> m_clock;
    std::optional<Step> m_undo, m_redo;
    SaveState m_saveState;
    QString m_path, m_problem;
};
