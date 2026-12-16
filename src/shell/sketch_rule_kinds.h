/**
 * @file
 * The rules that a member can give to shapes of a sketch, as the menu, the picker and the hints name them.
 */
#pragma once

#include <QKeySequence>
#include <QList>
#include <QString>

/** One rule, or Construction, which the member finds in the same place. */
struct RuleKind {
    QString id; ///< Such as `parallel`, as the core calls it. drawRule() has a sign for each.
    QString name, does, needs;
    QKeySequence key; ///< Empty for none.
};

/** All of them in the order of the menu, DLG-SKETCH-02.E2. */
const QList<RuleKind> &ruleKinds();
/** One of them; an empty one for an unknown ID. */
const RuleKind &ruleKind(const QString &id);
