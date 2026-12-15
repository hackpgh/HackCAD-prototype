/**
 * @file
 * What the windows know about the parameters of a project: the views `parameters` and `expression` of the core.
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

class Project;

/** What a formula comes to, or why it comes to nothing. */
struct FormulaResult {
    QString kind;         ///< `number`, `length`, `angle` or `yes_no`.
    QString shown;        ///< In the units of the project with its unit, such as "3/4 in".
    QString exact;        ///< The same with all its places, when `shown` is rounded; otherwise empty.
    QString other;        ///< A length in the other system, such as "19.05 mm"; otherwise empty.
    QString reason;       ///< Why there is no value; empty when there is one.
    qsizetype at = -1;    ///< Where in the text the reason is, as an index into it; -1 when it is about all of it.
};

/** A parameter of a project, or a value from its printer or the stock of a part, which can be used in the same way. */
struct ParameterShown {
    /** A place where it is used. */
    struct Use {
        bool parameter = false; ///< In the formula of another parameter; otherwise in a feature.
        QString id, name, field;
        QString part; ///< The ID of the part that it is in; empty for a parameter of the project.
    };
    QString id, name, text, kind; ///< `text` is its formula, as a field shows it in the units that the project has now.
    FormulaResult result;
    QList<Use> uses;
    QString scope;        ///< PROJECT_SCOPE, or the ID of the part that it belongs to; for a value of the printer empty.
    QString group;        ///< The heading that it stands under; empty for none.
    bool exposed = false; ///< A setting of a library part, which the formulas of others can use as "rail.length".
    QString last;         ///< While it has no value: the one before, which stays in use.
    QString hides;        ///< For one of a part: the value of the project with the same name, which does not count in that part.
    QString source;       ///< For a value from outside the project: the name of the printer or the stock; otherwise empty.
};

/** The scope of the parameters that count in all parts. */
inline constexpr QLatin1StringView PROJECT_SCOPE("document");

/** The parameters of a project in their order. */
QList<ParameterShown> readParameters(const Project &project);
/** The values that the printer and the stocks of the parts give, such as `printer.slip`. Nothing in the project changes them. */
QList<ParameterShown> readOutsideValues(const Project &project);

/** A name as formulas write it, and what it stands for. */
struct NameShown {
    QString name;
    ParameterShown value;
};

/**
 * The names that a formula can use. Those of its own part come first and hide those of the project.
 * @param owner the ID of what has the formula: a parameter, a part or a feature; for anything else only those of the project count
 */
QList<NameShown> namesFor(const Project &project, const QString &owner = {});

/** A place where a value is used, such as "Extrude 2: distance". */
QString placeOf(const ParameterShown::Use &use);

/**
 * Works a formula out.
 * @param kind what is wanted, as in FormulaResult::kind; any when empty
 * @param owner the ID of what would get the formula: a parameter, also to find loops, or the part or feature whose names count
 *        first; empty for a formula of the project
 */
FormulaResult readFormula(const Project &project, const QString &formula, const QString &kind = {}, const QString &owner = {});

/** The names in a formula that stand for something, each once. */
QStringList namesIn(const QString &formula, const QList<NameShown> &names);
