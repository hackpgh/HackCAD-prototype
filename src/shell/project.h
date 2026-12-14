/**
 * @file
 * The open project as the windows see it.
 */
#pragma once

#include "hackcad/hc_api.h"

#include <QDateTime>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>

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

    /** What the project shows lengths in. */
    struct Units {
        QString id;        ///< `mm`, `in_fractions` or `in_decimals`.
        QString precision; ///< The smallest step that is shown, such as "0.01" or "1/32".
        bool operator==(const Units &) const = default;
    };

    /** A length as people see it. */
    struct Length {
        QString text;         ///< In the units of the project, without the unit, such as "1 3/8".
        QString other;        ///< In the other system with its unit, such as "25 mm".
        bool rounded = false; ///< Whether the length has more places than `text`.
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

    /** Gives a mesh back to the core. */
    struct FreeMesh {
        void operator()(const hc_mesh *mesh) const { hc_free_mesh(mesh); }
    };
    /** Triangles and edge lines of a body, until it is destroyed. */
    using Mesh = std::unique_ptr<const hc_mesh, FreeMesh>;

    /** A new, empty project that keeps no recovery data. */
    explicit Project(QObject *parent = nullptr);
    /** A new, empty project. */
    explicit Project(Recovery recovery, QObject *parent = nullptr);
    /** Closes the project without saving, which also deletes its recovery data. */
    ~Project() override;

    /** Runs one command, JSON as in hc_schema.json; false when it was refused. */
    bool execute(const QByteArray &command);

    /**
     * Puts a new, empty project of a type in the place of this one; false when there is no such type.
     * @param type the ID of the type
     * @param profiles the types to look in; null for the built-in ones
     * @param units as in Units::id; empty for those of the type
     */
    bool create(const QString &type, const hc_profiles *profiles = nullptr, const QString &units = {});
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

    /** The features of the project, by ID. Those that make a body have it under the same ID. */
    const QSet<QString> &features() const { return m_features; }
    /** Computes the mesh of a body as it is now; null when the feature makes none, or not with its present settings. */
    Mesh mesh(const QString &body);

    /** What the project shows lengths in. The command `set_units` changes it. */
    const Units &units() const { return m_units; }
    /** A length in millimetres, as text. */
    Length show(double length) const;
    /** Reads a length that somebody typed, in any unit, and gives millimetres; nothing when it is none, and problem() says why. */
    std::optional<double> readLength(const QString &text);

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
    /** Another project was opened; comes before featuresChanged(). */
    void opened();
    /** Features came or changed, and others went; comes before changed(). */
    void featuresChanged(const QStringList &changed, const QStringList &removed);
    /** The document, or what can be undone, is different. */
    void changed();
    /** units() is different; comes before changed(). */
    void unitsChanged();
    /** saveState() is different. */
    void saveStateChanged();

private:
    bool finish(int status);
    void readEvents();
    void readUnits();
    void readSaveState();
    void setSaveState(const SaveState &state);

    hc_context *m_context;
    std::function<QDateTime()> m_clock;
    std::optional<Step> m_undo, m_redo;
    SaveState m_saveState;
    Units m_units;
    QString m_path, m_problem;
    QSet<QString> m_features;
};
