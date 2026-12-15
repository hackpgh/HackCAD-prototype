#include "parameters.h"

#include "project.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStringList>

#include <algorithm>

namespace {

/** The index of a character that is counted from 1, as the core counts them; a QString counts some as two. */
qsizetype indexOf(const QString &text, int character) {
    if (character < 1)
        return -1;
    qsizetype at = 0;
    for (int i = 1; i < character && at < text.size(); ++i)
        at += text[at].isHighSurrogate() ? 2 : 1;
    return std::min(at, text.size());
}

FormulaResult resultFrom(const QJsonObject &view, const Project &project, const QString &formula) {
    FormulaResult result;
    result.reason = view[QLatin1StringView("reason")].toString();
    if (!result.reason.isEmpty()) {
        result.at = indexOf(formula, view[QLatin1StringView("position")].toInt());
        return result;
    }
    result.kind = view[QLatin1StringView("kind")].toString();
    result.shown = view[QLatin1StringView("shown")].toString();
    result.other = view[QLatin1StringView("other")].toString();
    if (view[QLatin1StringView("rounded")].toBool()) {
        constexpr int PLACES = 9;
        const double value = view[QLatin1StringView("value")].toDouble();
        if (result.kind != QLatin1StringView("length"))
            result.exact = QString::number(value, 'g', PLACES) + (result.kind == QLatin1StringView("angle") ? QStringLiteral("°") : QString());
        else if (project.units().id == QLatin1StringView("mm"))
            result.exact = QString::number(value, 'g', PLACES) + QStringLiteral(" mm");
        else
            result.exact = QString::number(value / 25.4, 'g', PLACES) + QStringLiteral(" in");
    }
    return result;
}

} // namespace

QList<ParameterShown> readParameters(const Project &project) {
    QList<ParameterShown> all;
    const auto view = QJsonDocument::fromJson(project.query(QStringLiteral("parameters")).value_or(QByteArray()));
    for (const auto &entry : view[QLatin1StringView("parameters")].toArray()) {
        const auto read = entry.toObject();
        ParameterShown parameter;
        parameter.id = read[QLatin1StringView("id")].toString();
        parameter.name = read[QLatin1StringView("name")].toString();
        parameter.text = read[QLatin1StringView("text")].toString();
        parameter.kind = read[QLatin1StringView("kind")].toString();
        parameter.result = resultFrom(read[QLatin1StringView("result")].toObject(), project, parameter.text);
        for (const auto &place : read[QLatin1StringView("uses")].toArray()) {
            const auto use = place.toObject();
            parameter.uses.append({use[QLatin1StringView("kind")].toString() == QLatin1StringView("parameter"),
                                   use[QLatin1StringView("id")].toString(), use[QLatin1StringView("name")].toString(),
                                   use[QLatin1StringView("field")].toString()});
        }
        all.append(parameter);
    }
    return all;
}

FormulaResult readFormula(const Project &project, const QString &formula, const QString &kind, const QString &parameter) {
    QJsonObject arguments{{QStringLiteral("formula"), formula}};
    if (!kind.isEmpty())
        arguments[QStringLiteral("kind")] = kind;
    if (!parameter.isEmpty())
        arguments[QStringLiteral("parameter")] = parameter;
    QString reason;
    const auto view = project.query(QStringLiteral("expression"), QJsonDocument(arguments).toJson(QJsonDocument::Compact), &reason);
    if (!view) {
        FormulaResult result;
        result.reason = reason;
        return result;
    }
    return resultFrom(QJsonDocument::fromJson(*view).object(), project, formula);
}

QStringList namesIn(const QString &formula, const QList<ParameterShown> &parameters) {
    static const QRegularExpression word(QStringLiteral("[\\p{L}_][\\p{L}\\p{M}\\p{N}_]*"));
    QStringList names;
    for (const auto &match : word.globalMatch(formula)) {
        const auto name = match.captured();
        if (!names.contains(name) && std::any_of(parameters.begin(), parameters.end(), [&](const auto &one) { return one.name == name; }))
            names << name;
    }
    return names;
}
