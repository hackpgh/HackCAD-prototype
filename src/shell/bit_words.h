/**
 * @file
 * The words for the types, cuts and materials of the tool library, and for the operations of a machining job, by their IDs in the schema.
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

/** An ID in files and what people read for it. */
struct BitWord {
    QString id, name;
};

/** The types of bits. */
QList<BitWord> bitTypes();
/** Which way the chips go; the first is for a bit of which nobody said. */
QList<BitWord> bitFlutes();
/** What bits cut. */
QList<BitWord> cutMaterials();

/**
 * An operation of a job: its type, its name, what it is for in one sentence of at most 90 characters, what to click in the view for it, and
 * what it asks of its bit, by the names in `cam_need`. Nothing to click is for one that somebody cannot add to a job yet.
 */
struct CutKind {
    QString id, name, line, pick;
    QStringList needs;
    bool isForBoards = false; ///< Only a circuit board has it, so the list of the panel leaves it out.
};
QList<CutKind> cutKinds();
/** The kind with this ID; null for a type that this version has no words for. */
const CutKind *cutKind(const QString &type);
