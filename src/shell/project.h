/**
 * @file
 * The open project as the windows see it.
 */
#pragma once

#include <QObject>
#include <QString>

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

    /** A new, empty project. */
    explicit Project(QObject *parent = nullptr);
    /** Closes the project without saving. */
    ~Project() override;

    /** Runs one command, JSON as in hc_schema.json; false when it was refused. */
    bool execute(const QByteArray &command);

    /** What undo would take back, if anything. */
    const std::optional<Step> &undoStep() const { return m_undo; }
    /** What redo would bring back, if anything. */
    const std::optional<Step> &redoStep() const { return m_redo; }

public slots:
    /** Takes back the last step. */
    void undo();
    /** Brings back the step that was undone last. */
    void redo();

signals:
    /** The document, or what can be undone, is different. */
    void changed();

private:
    bool finish(int status);
    void readEvents();

    hc_context *m_context;
    std::optional<Step> m_undo, m_redo;
};
