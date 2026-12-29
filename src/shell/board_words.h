/**
 * @file
 * What the core finds on a circuit board, in one plain sentence each (UXR-ELEC-003 C1).
 */
#pragma once

#include <QJsonObject>
#include <QString>

class Project;

namespace board_words {

/** A refusal of the core as members read it: without the code that some start with, such as `below_bit_minimum: `. */
QString withoutCode(const QString &reason);

/** What is wrong, from an entry of `errors` of the view `board_check`, or of `faults` of a preview; `board` names the nets. */
QString findingText(const Project &project, const QJsonObject &board, const QJsonObject &finding);

/** A connection that is not made yet, from an entry of `unrouted` or `airwires`. */
QString airwireText(const QJsonObject &wire);

/** The bit and the depth that the rules come from, or that they come from none (R-ELEC-009 C6, C7). */
QString rulesText(const Project &project, const QJsonObject &rules);

/** The result of the check, such as "1 error · 2 unrouted" (R-ELEC-010 C7). */
QString resultText(qsizetype errors, qsizetype unrouted);

/** What is joined in a group of holes, such as "Column 19, rows f–j: LDR1 leg, R2 leg · A0" (R-ELEC-005 C4). */
QString joinedText(const QJsonObject &joined);

/** How the legs of a part land, such as "All 30 legs land in free holes" (R-ELEC-004 C8); from an answer of `hole_preview`. */
QString legsText(const QJsonObject &preview);

/** What a kind of board is called, by its type in the project: "Perfboard" (R-ELEC-003 C1). */
QString typeText(const QString &type);

/** A rail of a board as it is called in a text: "top + rail". */
QString railText(const QString &rail);

} // namespace board_words
