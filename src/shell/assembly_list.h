/**
 * @file
 * The view `assembly` of the core as the window reads it: instances, sub-assemblies and what can be placed (R-ASM-001, R-ASM-002).
 */
#pragma once

#include "placement.h"

#include <QByteArray>
#include <QHash>
#include <QJsonArray>
#include <QList>
#include <QString>
#include <QStringList>

/**
 * What stands in the assembly. A path such as "inst-4/inst-2" tells the way to an instance through the sub-assemblies; the empty path
 * is the assembly of the project.
 */
struct AssemblyList {
    /** One placing, as the project keeps it. */
    struct Instance {
        QString id, name;
        QString parent;       ///< The sub-assembly that it belongs to; empty for the assembly of the project.
        QString kind, source; ///< `part` or `assembly`, and its ID.
        QString mode;         ///< `part`, `reference`, `footprint` or `mount`.
        QString missing;      ///< Why its source cannot be shown; empty when it can.
        bool hidden = false;
        bool still = false;   ///< It is the one that joints leave in its place (R-ASM-004 C10).
        render::Placement at; ///< In its parent.

        bool isGroup() const { return kind == QLatin1String("assembly"); }
    };
    /** A sub-assembly. */
    struct Group {
        QString name;
        int parts = 0; ///< All parts in it, also those of the sub-assemblies in it.
    };
    /** A part that can be placed. */
    struct Source {
        QString part, name, process;
        QStringList bodies;
    };
    /** A part that is seen. */
    struct Place {
        QString path, source;
        render::Placement at; ///< In the project.
        bool missing = false, hidden = false;
    };

    QList<Instance> instances;
    QHash<QString, Group> groups;
    QList<Source> sources;
    QList<Place> places;

    /** Reads the answer of the core. */
    static AssemblyList read(const QByteArray &answer);

    /** The instance that a path leads to; null when it is gone. */
    const Instance *instance(const QString &path) const;
    /** A part that can be placed, by its ID; null when there is none. */
    const Source *source(const QString &part) const;
    /** What belongs to a sub-assembly, or to the assembly of the project for an empty ID, in the order in which it was placed. */
    QList<const Instance *> in(const QString &group) const;
    /** The sub-assembly that a path leads to; empty for the empty path. */
    QString groupAt(const QString &path) const;
    /** Where what a path leads to stands in the project. */
    render::Placement placementOf(const QString &path) const;

    /** What a path is in. */
    static QString parentOf(const QString &path);
    /** The ID of the instance that a path leads to. */
    static QString lastOf(const QString &path);
    /** The path of an instance in what another path leads to. */
    static QString join(const QString &path, const QString &instance);
    /** Of the parts of `path`, the one directly in what `open` leads to; empty when `path` is not in there. */
    static QString unitIn(const QString &path, const QString &open);

private:
    QHash<QString, qsizetype> m_byId, m_sourceById;
};

/** A place from the twelve numbers that the core writes. */
render::Placement placementIn(const QJsonValue &value);
/** The twelve numbers of a place as the core reads them: the rows of its turn, then its shift. */
QJsonArray numbersOf(const render::Placement &at);
