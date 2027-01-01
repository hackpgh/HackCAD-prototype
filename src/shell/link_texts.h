/**
 * @file
 * What the window says of a board that is linked from KiCad (SCR-ELEC-04): how its file stands, and what a reload changed.
 */
#pragma once

#include "linked_boards.h"
#include "rebuild_state.h"

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace link_texts {

/** "2 parts moved, 1 hole added"; empty when nothing changed that the list names. */
QString countsText(const QJsonArray &changes);

/** "Controller board reloaded from KiCad: 2 parts moved, 1 hole added." */
QString reloadText(const LinkedBoard &board);

/** A change in the list: "Moved · SW9". */
QString changeText(const QJsonObject &change);

/** The steps that lost what they used with the board: "1 step lost what it used: Cut 1 (J1)."; empty for none. */
QString lostText(const QList<StepToFix> &steps, const QString &file);

/** How the file stands, for the panel; a time of today is said as a time, another one as a date. */
QString stateText(const LinkedBoard &board, const QDateTime &now);

/** What the banner says of a file that is missing, can't be read or lies on another computer. */
QString troubleText(const LinkedBoard &board, const QDateTime &now);

/** What the chip says when the pointer is on it: where the file is, and what changed last (SCR-ELEC-04 E1). */
QString chipTip(const LinkedBoard &board, const QDateTime &now);

/** Why a linked board is not edited here (R-ELEC-020 C9). */
QString readOnlyText();

} // namespace link_texts
