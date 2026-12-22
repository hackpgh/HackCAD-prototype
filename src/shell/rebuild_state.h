/**
 * @file
 * How the steps of the model stand after a rebuild, and how that looks beside their names.
 */
#pragma once

#include <QByteArray>
#include <QHash>
#include <QIcon>
#include <QList>
#include <QString>
#include <QStringList>
#include <QToolButton>

class QPainter;

#include <optional>

/** A mark beside the name of a step or a part. A step that is as it should be has none. */
struct StepMark {
    enum class Kind { Check, Failed, NotBuilt, Suppressed, Off };
    Kind kind;
    QString text;      ///< What it means, for the tooltip and for screen readers.
    QString said = {}; ///< What screen readers say after the name instead of the kind, such as "off, only when magnets is yes".
    bool operator==(const StepMark &) const = default;
};

/** The marks by the IDs of the steps and parts that have one. */
using StepMarks = QHash<QString, StepMark>;

/** A step that asks for somebody: it could not be built, or it was and wants to be looked at. */
struct StepToFix {
    QString id, name;
    bool failed = false;
    QString reason, advice; ///< What is wrong, and what can be done about it, each in whole sentences; may be empty.
    QString error;          ///< Of a failed step, as the core names it, such as `too_large`; `kernel_failure` for one it does not know.
    bool operator==(const StepToFix &) const = default;
};

/** What a rebuild left to say. */
struct RebuildState {
    StepMarks marks;
    QStringList failed;        ///< The names of the steps that cannot be built, in the order of the history.
    QString reason, advice;    ///< Of the first of them: what is wrong, and what can be done about it.
    bool showsLastGood = true; ///< Whether something is on the screen of every body that could not be built.
    int toCheck = 0;           ///< How many steps were built but want to be looked at.
    QList<StepToFix> toFix;    ///< All of these and the failed ones: first those that failed.
    int unnamed = 0;           ///< How many faces no step could give a name of their own (R-HIST-004 C9).
    bool operator==(const RebuildState &) const = default;
};

/** The mark of a step that is off by its condition, such as "magnets = yes" (R-PRM-013 C5, C7; SCR-PARAM-04.A1). */
StepMark offMark(const QString &condition);

/** Reads the view `rebuild` of the core. */
RebuildState readRebuildState(const QByteArray &view);

/** The picture of a mark: each kind has a shape of its own, not only a colour. It follows the theme and the scale. */
QIcon markIcon(StepMark::Kind kind);

/** A step in the History line: a button that shows a mark with an icon and a border, and in its description. */
class StepButton : public QToolButton {
public:
    /** A button without a mark. `description` is what its tooltip says first, such as "Extrude 1 in Part 1". */
    StepButton(const QString &name, const QString &description);

    /** Shows a mark, or takes it away. */
    void setMark(const std::optional<StepMark> &mark);
    /** The mark it shows. */
    const std::optional<StepMark> &mark() const { return m_mark; }

protected:
    void paintEvent(QPaintEvent *event) override;
    /** Draws the border of a failed step, solid, or of one that is not built, dashed, around the button. */
    void paintMarkFrame(QPainter &painter) const;

private:
    QString m_description;
    std::optional<StepMark> m_mark;
};
