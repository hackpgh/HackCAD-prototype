/**
 * @file
 * The rules of the open sketch, for the marks in the view, the list and the menus.
 */
#pragma once

#include "project.h"

#include <QHash>
#include <QJsonArray>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

#include <optional>

/** How a shape of a sketch is held, as the solver says. */
enum class ShapeState {
    Free,     ///< Something of it can still move.
    Defined,  ///< Nothing of it can.
    Conflict, ///< Its rules can't all be kept.
    Projected ///< It follows an edge of the model.
};

/** A shape of a sketch, or one of its points. */
struct SketchItem {
    QString entity;
    QString at; ///< `start`, `end` or `center`; empty for the shape itself.
    bool operator==(const SketchItem &) const = default;
};
/** Items as the core reads them. */
QJsonArray writeItems(const QList<SketchItem> &items);

/** One line of the list of rules. The rules of an equal set make one together. */
struct SketchRow {
    QStringList rules; ///< IDs. The first one names the row.
    QString type, text;
    QString size;   ///< Of a dimension, such as `40 mm`.
    QString letter; ///< Of an equal set.
    QList<SketchItem> items;
    QStringList groups; ///< The shapes that it ties.
    bool hidden = false, conflict = false, driving = true;

    /** What names it as long as it is there. */
    QString id() const { return rules.value(0); }
    bool isDimension() const { return !size.isEmpty(); }
    bool operator==(const SketchRow &) const = default;
};

/**
 * The rules of the open sketch as the core reads them out, the one that the pointer is on and the one that was chosen, wherever that
 * was: in the view, or in the list. Everything that changes a rule goes through here, each in one step of undo.
 */
class SketchRules : public QObject {
    Q_OBJECT
public:
    explicit SketchRules(Project &project, QObject *parent) : QObject(parent), m_project(project) {}

    /** Reads the rules of a sketch; none for an empty ID. */
    void read(const QString &sketch);

    const QList<SketchRow> &rows() const { return m_rows; }
    /** The row that a rule is in; null for an unknown one. */
    const SketchRow *row(const QString &rule) const;
    /** How a shape is called, such as "Top edge". */
    QString nameOf(const QString &entity) const { return m_names.value(entity); }
    /** How a shape is held. What takes part in a refused rule is in conflict until clearClash(). */
    ShapeState stateOf(const QString &entity) const;
    /** Whether a row fights others, or a refused rule would fight it. */
    bool isWrong(const SketchRow &row) const { return row.conflict || m_clash.contains(row.id()); }

    /** Says which rules of the sketch can't all be kept, and what to do; empty when there are none. */
    QString conflict() const;

    /** The IDs of the rows that the pointer is on and that was chosen; empty for none. */
    const QString &lit() const { return m_lit; }
    const QString &chosen() const { return m_chosen; }
    void light(const QString &rule);
    void choose(const QString &rule);
    /** Whether a shape is lit because a rule that ties it is, R-SKT-017 C4. */
    bool isLit(const QString &entity) const;

    /** Adds a rule; false when it was not, and said() tells why. One that fights others leaves everything as it is and shows those. */
    bool add(const QString &type, const QList<SketchItem> &items);
    /** Removes the rules of a row. */
    void remove(const SketchRow &row);
    /** Hides the mark of a row, or shows it again. The rule stays in force. */
    void hide(const SketchRow &row, bool hidden);
    /** Forgets which rules a refused one would fight. */
    bool clearClash();

signals:
    /** Other rules, or other states of the shapes. */
    void changed();
    /** Another row is lit or chosen. */
    void marked();
    void said(const QString &note);

private:
    Project &m_project;
    QString m_sketch;
    QList<SketchRow> m_rows;
    QHash<QString, qsizetype> m_places; ///< Of each rule in the rows.
    QHash<QString, QString> m_names;
    QHash<QString, ShapeState> m_states;
    QString m_lit, m_chosen;
    QSet<QString> m_clash, m_torn; ///< The first rules of the rows that a refused rule fights, and the shapes of those.
};
