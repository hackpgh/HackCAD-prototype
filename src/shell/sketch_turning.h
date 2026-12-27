/**
 * @file
 * The turning profile that is open: what is wrong with it, what stays square, and turning the blank to it (R-WOOD-013).
 */
#pragma once

#include "parameters.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <optional>

class Project;
struct SketchState;

/**
 * Follows the open sketch while it is a turning profile. The station above which the blank stays square belongs to the step that turns
 * it: before there is one, it is kept here until the profile is revolved; after that each change goes to the step at once.
 */
class SketchTurning : public QObject {
    Q_OBJECT
public:
    explicit SketchTurning(Project &project, QObject *parent = nullptr);

    /** Follows a sketch, or none; reads what is wrong with it now. */
    void setSketch(const std::optional<SketchState> &sketch);
    /** Whether a turning profile is open. */
    bool isOpen() const { return !m_sketch.isEmpty(); }
    /** Whether nothing of the outline is drawn yet. */
    bool isEmpty() const { return m_isEmpty; }
    /** Whether the profile can be revolved as it is. */
    bool isReady() const { return m_state[QLatin1StringView("ready")].toBool(); }
    /** Whether the blank is turned to this profile already. */
    bool isTurned() const { return !step().isEmpty(); }
    /** What is wrong, worst first, as the view `turning` of the core gives it. */
    QJsonArray faults() const { return m_state[QLatin1StringView("faults")].toArray(); }
    /** What to say of the worst of it; empty when nothing is wrong. */
    QString problem() const;
    /** All of that, worst first. */
    QStringList problems() const;
    /** The station above which the blank stays square, as it was typed; empty for a part that is round all over. */
    QString square() const { return m_square; }
    /** Sets it, or takes it away with an empty text. @return why it cannot be so; empty when it is done */
    QString setSquare(const QString &formula, const QList<NewParameter> &create);
    /** Turns the blank to the profile, unless it is turned to it already. @return why not; empty when it is done */
    QString revolve();

signals:
    /** Another sketch, another state of it or another station. */
    void changed();

private:
    void read();
    QString step() const { return m_state[QLatin1StringView("step")].toString(); }
    QString send(const QString &command, const QJsonObject &args);
    std::optional<double> lengthOf(const QString &formula, const QList<NewParameter> &create) const;

    Project &m_project;
    QString m_sketch; ///< Empty while no turning profile is open.
    bool m_isEmpty = true;
    QJsonObject m_state;
    QString m_square;
    QList<NewParameter> m_create; ///< The parameters that the station needs, made with the step.
};
