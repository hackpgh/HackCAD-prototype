/**
 * @file
 * The rules of the open sketch, for the marks in the view, the list and the menus.
 */
#pragma once

#include "latest_job.h"
#include "parameters.h"
#include "project.h"

#include "vec.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QSet>
#include <QString>
#include <QStringList>

#include <cstdint>
#include <memory>
#include <optional>

/** How a shape of a sketch is held, as the solver says. */
enum class ShapeState {
    Free,     ///< Something of it can still move.
    Defined,  ///< Nothing of it can.
    Conflict, ///< Its rules can't all be kept.
    Projected, ///< It follows an edge of the model.
    Lost,     ///< It did, and that edge is gone (R-SKT-027).
    Reference ///< It shows another sketch (R-SKT-041), or did.
};

/** Whether it follows an edge of the model, or did: then nothing in the sketch moves it. */
inline bool isLinked(ShapeState state) { return state == ShapeState::Projected || state == ShapeState::Lost; }
/** Whether nothing in the sketch moves it, as it follows an edge of the model or another sketch. */
inline bool isHeld(ShapeState state) { return isLinked(state) || state == ShapeState::Reference; }

/** A shape of a sketch, or one of its points. */
struct SketchItem {
    QString entity;
    QString at; ///< `start`, `end` or `center`; empty for the shape itself.
    bool operator==(const SketchItem &) const = default;
};
/** Items as the core reads them. */
QJsonArray writeItems(const QList<SketchItem> &items);

/** A way in which something can still change. */
struct SketchDirection {
    enum class Kind { Move, Turn, Size };
    Kind kind = Kind::Size;
    render::Vec2 at; ///< The way of a move, which goes to and fro; or the point that a turn is about.
    bool operator==(const SketchDirection &) const = default;
};

/** What the member sees as one shape, such as a rectangle with its helpers. */
struct SketchFigure {
    QString name;         ///< Such as "Rectangle 1".
    QStringList entities; ///< All that belongs to it.
    QStringList edges;    ///< Those that are seen as the shape.
    QStringList missing;  ///< What is not set yet, such as "width", each word once.
    QList<SketchDirection> directions; ///< How it can move as a whole.
    bool placed = false;  ///< Whether it can't, so that Lock position has nothing to do.
};

/** One line of the list of rules. The rules of an equal set make one together. */
struct SketchRow {
    QStringList rules; ///< IDs. The first one names the row.
    QString type, text;
    QString size;   ///< Of a dimension, such as `40 mm`.
    QString letter; ///< Of an equal set.
    QList<SketchItem> items;
    QStringList groups; ///< The shapes that it ties.
    bool hidden = false, conflict = false, driving = true;
    QString written = {};   ///< Of a dimension: its size as somebody would type it, with all its places.
    QString label = {};     ///< Of a dimension: what people call it, such as "width".
    QString formula = {};   ///< What gives it its size; empty when that is a plain number.
    QStringList names = {}; ///< The parameters in the formula.
    QStringList flips = {}; ///< Of an angle: the other values that it could have, such as `75°` (R-SKT-029 C5).

    /** What names it as long as it is there. */
    QString id() const { return rules.value(0); }
    bool isDimension() const { return !size.isEmpty(); }
    bool operator==(const SketchRow &) const = default;
};

/**
 * A rule that cannot hold beside the others, and what can be done (R-SKT-023, R-SKT-024). It is not in the sketch, so nothing has changed
 * and a file that is saved meanwhile knows nothing of it.
 */
struct SketchQuestion {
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
    SketchRow added; ///< The new rule as the list would have it, without an ID.
    QJsonObject drawn; ///< Where it measures, when it is a dimension that was placed with the tool.
    QString changes; ///< The dimension that would have another size; empty for a new rule.
};

/**
 * The rules of the open sketch as the core reads them out, the one that the pointer is on and the one that was chosen, wherever that
 * was: in the view, or in the list. Everything that changes a rule goes through here, each in one step of undo.
 */
class SketchRules : public QObject {
    Q_OBJECT
public:
    SketchRules(Project &project, QObject *parent);

    /** Reads the rules of a sketch; none for an empty ID. */
    void read(const QString &sketch);

    const QList<SketchRow> &rows() const { return m_rows; }
    /** The row that a rule is in; null for an unknown one. */
    const SketchRow *row(const QString &rule) const;
    /** How a shape is called, such as "Top edge". */
    QString nameOf(const QString &entity) const { return m_names.value(entity); }
    /** How a shape is held. What a rule in question ties, or one that it fights, is in conflict until there is an answer. */
    ShapeState stateOf(const QString &entity) const;
    /** Whether a row fights others, or the rule in question, or is that one. */
    bool isWrong(const SketchRow &row) const { return row.conflict || row.rules.isEmpty() || m_clash.contains(row.id()); }

    /** What is still free, in one sentence for the status bar (R-SKT-021); empty when nothing is drawn. */
    QString sentence() const { return !m_question ? m_sentence : tr("Two rules disagree"); }
    /** The shapes that are drawn. */
    const QList<SketchFigure> &shapes() const { return m_shapes; }
    /** How something can still change; nothing for what is not free. */
    QList<SketchDirection> directionsOf(const QString &entity) const { return m_directions.value(entity); }
    /** The IDs of all that can still change, in the order of the sketch; none while rules disagree. */
    QStringList freeEntities() const;

    /** Says which rules can't all be kept, and what to do; empty when there are none. */
    QString conflict() const;

    /** The IDs of the rows that the pointer is on and that was chosen last; empty for none. */
    const QString &lit() const { return m_lit; }
    const QString &chosen() const { return m_chosen; }
    void light(const QString &rule);
    /** The row that the pointer is on, in the list or at its mark; null for none. The rest of the sketch is dimmed meanwhile (R-SKT-050). */
    const SketchRow *hovered() const { return m_lit.isEmpty() ? nullptr : row(m_lit); }
    /** Chooses this row alone, or none. */
    void choose(const QString &rule);
    /** Chooses one more row, or one less. */
    void chooseAlso(const QString &rule);
    bool isChosen(const QString &rule) const { return !rule.isEmpty() && (rule == m_chosen || m_others.contains(rule)); }
    /** All that are chosen, in the order of the list. */
    QList<SketchRow> allChosen() const;
    /** Whether a shape is lit because a rule that ties it is, R-SKT-017 C4. */
    bool isLit(const QString &entity) const;

    /**
     * Adds a rule, for a dimension with its size in mm or radians. True when it was. Otherwise said() tells why, or it fights others:
     * then everything stays as it is and question() has the ways out. Any change of the project answers that with keepOld().
     */
    bool add(const QString &type, const QList<SketchItem> &items, const std::optional<double> &value = {});
    /** Gives a dimension another size, like add(). */
    bool change(const QString &rule, double value);
    /**
     * The same with a formula, whose new names are made in the same step of undo.
     * @return why not, instead of said(); empty when it was done, or when question() has the ways out
     */
    QString change(const QString &rule, const QString &formula, const QList<NewParameter> &create);
    /**
     * Adds the dimension that the view `sketch_dimension` offers, with a formula for its size and new names. Returns like the last one.
     */
    QString addOffered(const QJsonObject &offer, const QString &formula, const QList<NewParameter> &create);
    /** Lets a dimension give its size from now on, the one that it has; or only measure (R-SKT-031 C5). */
    void drive(const SketchRow &row, bool driving);
    /** Shows a radius as a diameter, or the other way round (R-SKT-028 C4). Nothing moves. */
    void switchRound(const SketchRow &row);
    /** Shows another one of the values of an angle, as its row names them. Nothing moves (R-SKT-029 C6). */
    void flip(const SketchRow &row, qsizetype flip);
    /** Keeps the label of a dimension in a place of the sketch, or lets it find one. */
    void placeLabel(const QString &rule, const std::optional<render::Vec2> &at);
    /** Lets one parameter give the sizes of these rows (R-PRM-007): a new one with a name, or the one with an ID. Says why not. */
    QString useParameter(const QList<SketchRow> &sizes, const QString &name, const QString &parameter);
    /** Why one parameter can't give these sizes; empty when it can. */
    QString whyNotShared(const QList<SketchRow> &sizes) const;
    /** The sketch that is read; empty for none. */
    const QString &sketch() const { return m_sketch; }
    /**
     * What the member has to choose; nothing most of the time. In a large sketch it comes with its first way, and the others are
     * looked for beside the window until waysFound(); the member can answer meanwhile, and that ends the search.
     */
    const std::optional<SketchQuestion> &question() const { return m_question; }
    /** Answers the question: takes out what one of its ways says and adds the new rule, in one step of undo. */
    void keepNew(qsizetype way);
    /** Answers it: nothing changes. False when there was no question. */
    bool keepOld();
    /** Answers it: the new size only measures. */
    void makeReference();
    /** Puts the shapes of these items in place where they are, or all shapes for no items (R-SKT-022); said() tells why not. */
    void lockPosition(const QList<SketchItem> &items);
    /** Removes the rules of a row, or of several. */
    void remove(const SketchRow &row) { remove(QList<SketchRow>{row}); }
    void remove(const QList<SketchRow> &rows);
    /** Hides the mark of a row, or shows it again. The rule stays in force. */
    void hide(const SketchRow &row, bool hidden);

signals:
    /** Other rules, or other states of the shapes. */
    void changed();
    /** Another row is lit or chosen. */
    void marked();
    void said(const QString &note);
    /** The question has all its ways now, and still the same focus and texts otherwise. */
    void waysFound();
    /** Somebody wants the menu of a size, which stands in this place on the screen. */
    void menuWanted(const QString &rule, const QRect &place, const QPoint &at);
    /** Somebody wants to type a new value for a size that is there, as the Dimension tool would add it again (R-SKT-049 C2). */
    void sizeWanted(const QString &rule);
    /** The bin of the rule of a group of corners was used: the Corners panel asks what to do with them (SCR-SKETCH-02 S4). */
    void cornersWanted(const SketchRow &row);

private:
    bool ask(const QString &command, QJsonObject args, QString &why);
    void sayMeasures(const QString &rule);
    void doAloud(const QString &command, QJsonObject args);
    bool askAloud(const QString &command, const QJsonObject &args);
    QJsonArray placesOf(const QList<SketchRow> &sizes) const;
    void answer(const QString &name, const QJsonValue &value);
    /** The question that the other ways are looked for, by its number, and what the core took to look for them. */
    struct OtherWays {
        std::uint64_t question = 0;
        std::shared_ptr<hc_apart> apart;
    };
    void lookFurther(const QJsonObject &args);
    void found(const OtherWays &asked, const std::optional<QByteArray> &text);

    Project &m_project;
    QString m_sketch;
    QList<SketchRow> m_rows;
    QHash<QString, qsizetype> m_places; ///< Of each rule in the rows.
    QHash<QString, QString> m_names;
    QHash<QString, ShapeState> m_states;
    QHash<QString, QList<SketchDirection>> m_directions;
    QList<SketchFigure> m_shapes;
    QStringList m_free;
    QString m_sentence;
    QString m_lit, m_chosen;
    QStringList m_others; ///< Those that are chosen besides.
    std::optional<SketchQuestion> m_question;
    QString m_command; ///< What adds the rule in question, with these arguments.
    QJsonObject m_args, m_drawn;
    QSet<QString> m_clash, m_torn; ///< The first rules of the rows that it fights, and the shapes of all that.
    std::uint64_t m_asked = 0; ///< How many questions there were; the number of the latest.
    LatestJob<OtherWays, std::optional<QByteArray>> m_otherWays; ///< Last, so that its thread ends before the rest goes.
};
