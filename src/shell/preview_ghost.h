/**
 * @file
 * The ghost of a step that a tool of the Model tab is about to add (R-FEAT-009, SCR-MODEL-05 E9, S2, S4).
 */
#pragma once

#include "project.h"
#include "renderer.h"

#include <QJsonObject>
#include <QObject>
#include <QString>

#include <cstdint>
#include <memory>

struct ViewColours;

/**
 * Asks the core for a ghost of a command (R-FEAT-008) whenever the values change, and draws the newest one that is ready: translucent
 * in the preview blue with dashed edges, what a cut takes away as the volume it removes (R-FEAT-009 C2). One that cannot be built
 * turns the last ghost red and keeps its reason (C6). The last ghost stays until the next one is ready (S4). Changes nothing in the
 * project.
 */
class PreviewGhost : public QObject {
    Q_OBJECT
public:
    /** A ghost of the steps of a project, which must live longer. */
    PreviewGhost(Project &project, QObject *parent);

    /** Asks for a ghost of what this command would add; a refused one turns the ghost red with the reason of the core. */
    void request(const QString &type, const QJsonObject &args);
    /** Forgets the ghost and drops what was asked for: the tool ended. */
    void clear();

    /** Whether the ghost answers the last request, rather than one before it. */
    bool isCurrent() const { return m_shown == m_asked; }
    /** Whether the ghost that answers the last request cannot be built, so that Enter does nothing (C6). */
    bool blocks() const { return isCurrent() && m_failed; }
    /** Whether the ghost is red: what was asked for last that is ready cannot be built. */
    bool isFailed() const { return m_failed; }
    /** Why, with what to do; empty while it can be built. */
    const QString &reason() const { return m_reason; }
    /** Of a ghost that can be built but is worth a look, what to look at, as "Breaks through the other side."; empty otherwise. */
    const QString &check() const { return m_check; }
    /** What the core tells about where things lie in a ghost of artwork or of an inlay, or how well a relief follows its picture (`artwork_marks`, `inlay_marks`, `carving_marks`); empty for others and while red. */
    const QJsonObject &marks() const { return m_marks; }
    /** Of a red ghost: the face or edge of the body before it where the step failed, as the thinnest place of a wall (SCR-MODEL-07 S2); 0 when it names none. */
    std::uint32_t failedElement() const { return m_element; }
    /** Whether the ghost is what a cut takes away. */
    bool removes() const { return m_removes; }
    /** The shape of the ghost; null before the first one is ready. */
    const std::shared_ptr<const render::Body> &body() const { return m_body; }

    /** Draws what a cut takes away in red, also when it can be built, as the holes of a library part have it (R-LIB-013 C1). */
    void showCutsRed() { m_redCuts = true; }
    /** Adds the ghost to the picture. */
    void draw(render::View &view, const ViewColours &colours) const;

signals:
    /** Another ghost is ready, or it was cleared. */
    void changed();

private:
    void take(quint64 number);
    void show(const std::shared_ptr<const render::Body> &body);

    Project &m_project;
    quint64 m_asked = 0, m_shown = 0; ///< The numbers of the last request and of the ghost that is shown; 0 for a refused request.
    bool m_failed = false, m_removes = false, m_redCuts = false;
    std::uint32_t m_element = 0;
    QString m_reason, m_check;
    QJsonObject m_marks;
    std::shared_ptr<const render::Body> m_body, m_edges;
};
