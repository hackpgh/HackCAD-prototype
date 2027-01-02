/**
 * @file
 * The open project as the windows see it.
 */
#pragma once

#include "hackcad/hc_api.h"

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <utility>

class QJsonArray;
struct HistoryPart;

/**
 * Holds the core's document, sends it commands and tells the windows what its events say.
 *
 * It is the one owner of the copies of the model that the windows read (features(), bodies(), rebuild(), parts() and the rest): they
 * are written by the read functions alone, on the window's thread, from the core's events, and the windows never write them. The
 * thread of the core only wakes it, through hc_on_rebuild(), and the events are then read on the window's thread (A-UI-1 K6). Work
 * that the shell itself does beside the window goes through a LatestJob.
 */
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

    /** What a new project starts with. */
    struct Start {
        QString type;         ///< The ID of its type.
        QString name;         ///< What to call it until it has a file.
        QString units;        ///< As in Units::id; empty for those of the type.
        QStringList toolSets; ///< The IDs of the tool sets to add to the type.
    };

    /** A rebuild that runs on the thread of the core. */
    struct Rebuild {
        bool isRunning = false;
        int done = 0, steps = 0; ///< How many of its steps are ready, and how many it has.
        bool operator==(const Rebuild &) const = default;
    };

    /** A step of a part. */
    struct Feature {
        QString id, type, name;
    };

    /** A part and its steps in their order. */
    struct Part {
        QString id, name;
        QList<Feature> features;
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
     * Runs one command as execute() does, but its rebuild waits for requestRebuild() or the next change (hc_execute_later()): for the
     * moves of a drag, which are drawn at once while the model is rebuilt when the pointer rests (R-HIST-016 C3, C4).
     */
    bool executeLater(const QByteArray &command);
    /** Asks for the rebuild that executeLater() left waiting; does nothing when none waits. */
    void requestRebuild();
    /** executeLater() changed the document, and its rebuild was not asked for yet. */
    bool rebuildWaits() const { return m_rebuildWaits; }

    /**
     * Puts a new, empty project of a type in the place of this one; false when there is no such type.
     * @param type the ID of the type
     * @param profiles the types to look in; null for the built-in ones
     * @param units as in Units::id; empty for those of the type
     */
    bool create(const QString &type, const hc_profiles *profiles = nullptr, const QString &units = {});
    /**
     * Puts a new project in the place of this one; false when there is no such type, tool set or template.
     * @param starter a template, such as `box`, or a built-in sample to build it from (R-APP-015 C4); empty for an empty project
     */
    bool create(const Start &start, const hc_profiles *profiles = nullptr, const QString &starter = {});
    /** Opens a sample as a new project called `name`, without a file, so that saving asks where (R-LIB-011 C5). */
    bool openSample(const QString &path, const QString &name);
    /** What of the project a sample may include: `sample_offer` in hc_schema.json; nothing when the core refused. */
    std::optional<QByteArray> sampleOffer() const;
    /**
     * Publishes a saved project as a sample, `sample_publishing` in hc_schema.json (R-LIB-011 C1 to C3). It reads the file by
     * itself and touches no open project, so that it can run beside the window: a space folder may be slow.
     * @return `shown` or `waiting`; nothing when it was refused, and then `reason` says why
     */
    static std::optional<QString> publishSample(const QString &file, const QByteArray &publishing, QString *reason = nullptr);
    /** Opens a project file in the place of this project; false when that fails. Then this project stays as it was. */
    bool open(const QString &path);
    /** The same for a file that a newer HackCAD made, which open() refuses. Ask the user before. */
    bool openNewer(const QString &path);
    /** The version of the newer HackCAD that made the file, when that is why open() refused it; otherwise empty. */
    const QString &newerApp() const { return m_newerApp; }
    /** Closes the project without saving, and deletes its recovery data. What is left is empty and has no type to show. */
    void close();
    /** Whether no project is open: at the start, until one is created, opened or changed, and after close(). */
    bool isClosed() const { return m_closed; }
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

    /** The features of the project, by ID. Those that make a body have it under the same ID, once it is built. */
    const QSet<QString> &features() const { return m_features; }
    /** The bodies of the last rebuild that has ended, by ID: those that are on the screen. */
    const QSet<QString> &bodies() const { return m_bodies; }
    /** The mesh of one of them; null when it never had a shape. While a rebuild runs or a step fails, it is the last good one. */
    Mesh mesh(const QString &body);
    /** The mesh of a shape by its key, as the view `step_shapes` gives it, as fine as mesh(); on any thread. Null when the core no longer has it. */
    static Mesh shapeMesh(const QByteArray &shape);
    /** How far the rebuild is. */
    const Rebuild &rebuild() const { return m_rebuild; }

    /** A ghost of what a command would make (R-FEAT-008): `preview` in hc_schema.json, and its mesh, null when there is none. */
    struct Preview {
        QJsonObject result;
        Mesh mesh;
    };
    /**
     * Asks for a ghost of what a command would make, which changes nothing; previewReady() tells when it can be taken. A newer request
     * drops an older one. 0 when the core refused the command or it makes no step with a shape; then problem() says why.
     */
    quint64 requestPreview(const QByteArray &command);
    /** Takes the ghost that is ready, once; nothing when none is. */
    std::optional<Preview> takePreview();
    /** Drops the ghosts that are asked for or ready: the tool has ended. */
    void cancelPreview();
    /**
     * Waits until the bodies are those of the project as it is now, and passes that on; false when it takes longer. For tests:
     * the window never waits, it hears bodiesChanged().
     */
    bool waitForRebuild(int milliseconds = 60000);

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
    /** Whether the project file can be read but not written to, so that only another one can take the changes. */
    bool isReadOnly() const;
    /** The name of the file without its ending, or the name that a new project was given; may be empty. */
    const QString &name() const { return m_name; }
    /** The tool sets that were added to the type, by ID. */
    const QStringList &toolSets() const { return m_toolSets; }
    /** The parts with their steps. */
    const QList<Part> &parts() const { return m_parts; }
    /** The type that the project was made with, which may be missing on this computer. */
    QString type() const { return typeIn(nullptr).first; }
    /** The type it is shown as: the same, or the built-in one that it was made from when the profiles lack it. */
    QString usedType(const hc_profiles *profiles) const { return typeIn(profiles).second; }

    /** The size of a face in square millimetres, and whether it is flat; nothing when there is no such face. */
    std::optional<hc_face> measureFace(const QString &body, std::uint32_t face) const;
    /** The length of an edge in millimetres; nothing when there is no such edge. */
    std::optional<double> measureEdge(const QString &body, std::uint32_t edge) const;
    /** An area in square millimetres, as text with its unit. */
    QString showArea(double area) const;

    /**
     * Reads a view of the project with hc_query(), such as `project` or `outline`, as JSON. This is the only way to the
     * core that tests of the window get (R-APP-906 C7), and it changes nothing: no command, no event, no revision.
     * @param arguments a JSON object; `{}` for the views that take none
     * @return the view, or nothing when the core refused it; then `reason` says why
     */
    std::optional<QByteArray> query(const QString &view, const QByteArray &arguments = "{}", QString *reason = nullptr) const;
    /**
     * The view `history`, read and parsed (timeline.h), once for each change of the document: the windows that show it share
     * it. It is the history as the project is now, also in what hears the signals of a change. Keep the pointer while going
     * through the list, as the next change drops it. Empty when the core refused.
     */
    std::shared_ptr<const QList<HistoryPart>> history() const;
    /** How often history() has asked the core. For tests. */
    int historyReads() const { return m_historyReads; }
    /**
     * Takes what a view needs of the project as it is now, to read it beside the window with readApart(): `sketch_clash_ways`,
     * which takes seconds in a large sketch (R-SKT-023 C8). Like query() it changes nothing.
     * @return null when the core refused it; then `reason` says why
     */
    std::shared_ptr<hc_apart> queryApart(const QString &view, const QByteArray &arguments, QString *reason = nullptr) const;
    /**
     * Takes the shapes of bodies as the last rebuild left them, to write them as files beside the window (export_job.h). It changes
     * nothing. `request` is an `export_request` of hc_schema.json.
     * @return null when the core refused it, as while a rebuild runs; then `reason` says why
     */
    std::shared_ptr<hc_export> takeExport(const QByteArray &request, QString *reason = nullptr) const;
    /**
     * Takes the lines of a sketch or a flat face, to write them as a DXF or SVG file (cutting_job.h). It changes nothing. `request`
     * is a `cutting_request` of hc_schema.json.
     * @return null when the core refused it, as for a face that is not flat; then `reason` says why
     */
    std::shared_ptr<hc_cutting> takeCutting(const QByteArray &request, QString *reason = nullptr) const;
    /** Likewise with hc_take_process_export(), for an export into a folder for each process (R-FAB-003). */
    std::shared_ptr<hc_process_export> takeProcessExport(const QByteArray &request, QString *reason = nullptr) const;
    /** Likewise with hc_take_simulation(), for a job of the CAM tab (R-CAM-020); `request` is a `simulation_request`. */
    std::shared_ptr<hc_simulation> takeSimulation(const QByteArray &request, QString *reason = nullptr) const;
    /**
     * Likewise with hc_take_post(), for the files of a job (R-CAM-023); `request` is a `post_request`.
     * @param simulation of this job, done to its end; null for none
     */
    std::shared_ptr<hc_post> takePost(const QByteArray &request, const hc_simulation *simulation, QString *reason = nullptr) const;
    /**
     * Writes the circuit as a file for HackBench with hc_export_circuit() (R-ELEC-002). It changes nothing.
     * @return false when the core refused, as for a circuit without parts, or the file could not be written; then `reason` says why
     */
    bool exportCircuit(const QString &path, QString *reason = nullptr) const;
    /** Reads what queryApart() took, on any thread, as JSON; nothing when `stop` was set meanwhile or the core failed. */
    static std::optional<QByteArray> readApart(hc_apart &apart, const std::atomic<bool> &stop);

public slots:
    /** Asks the window to show the place where a value is used: a parameter in its list, or the field of a feature. */
    void showPlace(const QString &id, const QString &field) { emit placeWanted(id, field); }
    /** Takes back the last step. */
    void undo();
    /** Brings back the step that was undone last. */
    void redo();
    /** Makes a recovery copy if one is due. A timer calls it every second. */
    void tick();

signals:
    /** Another project was opened; comes before featuresChanged(), and before bodiesChanged() for the bodies that are gone. */
    void opened();
    /** Features came or changed, and others went; comes before changed(). */
    void featuresChanged(const QStringList &changed, const QStringList &removed);
    /** A rebuild has ended: these bodies look or stand differently, and those are gone. Meshes and measures are the new ones. */
    void bodiesChanged(const QStringList &changed, const QStringList &removed);
    /** rebuild() is different. */
    void rebuildMoved();
    /** Somebody wants to see where a value is used: the ID of a parameter or a feature, and the field in it. */
    void placeWanted(const QString &id, const QString &field);
    /** The document, or what can be undone, is different. */
    void changed();
    /** A command of the shell comes, in the format of the C interface: before anybody hears of its change. */
    void executing(const QByteArray &command);
    /** The command is done, or was refused; comes after changed(). Each executing() has one, the last that began first. */
    void executed(const QByteArray &command, bool isDone);
    /** A step was undone; comes after changed(). */
    void undone();
    /** A step that was undone is back; comes after changed(). */
    void redone();
    /** What a command did beside what was asked, in words, such as a part that a new limit moved. Comes after changed(). */
    void noticed(const QStringList &notices);
    /** units() is different; comes before changed(). */
    void unitsChanged();
    /** saveState() is different. */
    void saveStateChanged();
    /** name() or path() is different. */
    void nameChanged();
    /** A change of the project is on the screen, which took this many milliseconds; not after opening one. Comes after bodiesChanged(). */
    void rebuilt(qint64 milliseconds);
    /** The ghost that requestPreview() gave this number can be taken. */
    void previewReady(quint64 number);
    /** A dialog wrote files of the project: the format, such as "stl" or "pdf", or "plans" for the pages of a plan. The dialog says so. */
    void fileMade(const QString &kind);

private:
    bool finish(int status);
    bool finishOpening(int status);
    bool finishChange(int status);
    void poll();
    void readEvents();
    void readDocument(const QJsonArray &events);
    void readRebuild(const QJsonArray &events);
    void readOutline();
    void readUnits();
    std::pair<QString, QString> typeIn(const hc_profiles *profiles) const;
    void readSaveState();
    void setSaveState(const SaveState &state);

    hc_context *m_context;
    std::function<QDateTime()> m_clock;
    mutable std::shared_ptr<const QList<HistoryPart>> m_history; ///< Null until history() is asked after a change.
    mutable int m_historyReads = 0;
    std::optional<Step> m_undo, m_redo;
    SaveState m_saveState;
    Units m_units;
    QString m_path, m_problem, m_newerApp, m_name;
    QStringList m_toolSets;
    QList<Part> m_parts;
    QSet<QString> m_features, m_bodies;
    Rebuild m_rebuild;
    std::atomic<bool> m_isWoken = false; ///< While a poll() is on its way, which the thread of the core asked for.
    bool m_closed = true;
    bool m_rebuildWaits = false; ///< As rebuildWaits().
    bool m_isOpening = true; ///< Until the first change: what is built until then is no news for rebuilt().
};
