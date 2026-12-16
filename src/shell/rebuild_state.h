/**
 * @file
 * How the steps of the model stand after a rebuild, and how that looks beside their names.
 */
#pragma once

#include <QByteArray>
#include <QHash>
#include <QIcon>
#include <QString>
#include <QStringList>
#include <QToolButton>

#include <optional>

/** A mark beside the name of a step or a part. A step that is as it should be has none. */
struct StepMark {
    enum class Kind { Check, Failed, NotBuilt, Suppressed };
    Kind kind;
    QString text; ///< What it means, for the tooltip and for screen readers.
    bool operator==(const StepMark &) const = default;
};

/** The marks by the IDs of the steps and parts that have one. */
using StepMarks = QHash<QString, StepMark>;

/** What a rebuild left to say. */
struct RebuildState {
    StepMarks marks;
    QStringList failed;        ///< The names of the steps that cannot be built, in the order of the history.
    QString reason, advice;    ///< Of the first of them: what is wrong, and what can be done about it.
    bool showsLastGood = true; ///< Whether something is on the screen of every body that could not be built.
    int toCheck = 0;           ///< How many steps were built but want to be looked at.
    bool operator==(const RebuildState &) const = default;
};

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

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_description;
    std::optional<StepMark> m_mark;
};
