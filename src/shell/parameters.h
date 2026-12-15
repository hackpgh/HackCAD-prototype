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

/** A parameter of a project. */
struct ParameterShown {
    /** A place where it is used. */
    struct Use {
        bool parameter = false; ///< In the formula of another parameter; otherwise in a feature.
        QString id, name, field;
    };
    QString id, name, text, kind; ///< `text` is its formula, as a field shows it in the units that the project has now.
    FormulaResult result;
    QList<Use> uses;
};

/** The parameters of a project in their order. */
QList<ParameterShown> readParameters(const Project &project);

/**
 * Works a formula out.
 * @param kind what is wanted, as in FormulaResult::kind; any when empty
 * @param parameter the ID of the parameter that would get the formula, to find loops; empty when none would
 */
FormulaResult readFormula(const Project &project, const QString &formula, const QString &kind = {}, const QString &parameter = {});

/** The names in a formula that are those of parameters, each once. */
QStringList namesIn(const QString &formula, const QList<ParameterShown> &parameters);
