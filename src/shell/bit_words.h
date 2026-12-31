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

/** An operation of a job: its type, its name, what it is for, and what it asks of its bit, by the names in `cam_need`. */
struct CutKind {
    QString id, name, line;
    QStringList needs;
};
QList<CutKind> cutKinds();
/** The kind with this ID; null for a type that this version has no words for. */
const CutKind *cutKind(const QString &type);
