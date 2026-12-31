/**
 * @file
 * What the card about rules that cannot hold together asks, in a sketch and for the parts of an assembly.
 */
#pragma once

#include <QJsonArray>
#include <QList>
#include <QString>
#include <QStringList>

/** A new rule that cannot hold beside the others, and what can be done about it. */
struct ClashQuestion {
    /** A piece of the sentence, and the rules that it names; none for the words between. */
    struct Said {
        QString text;
        QStringList rules;
    };
    /** One way to keep the new rule. */
    struct Way {
        QStringList rules;   ///< What goes.
        QString removes;     ///< The same in words, such as "right half is 30".
        QString text;        ///< Says all that it does, such as "Keep 50 · removes: right half is 30".
        QJsonArray entities; ///< What would move, as it would be then.
    };
    QList<Said> said;
    QList<Way> ways; ///< What takes out the rule that was added last comes first. There is at least one.
    bool looking = false; ///< The ways after the first are still looked for, beside the window (R-SKT-023 C8).
    QString old;     ///< Says what stays otherwise, such as "Keep 60".
    QString measure; ///< Says that the new size would only measure; empty when the rule is no dimension.
};
