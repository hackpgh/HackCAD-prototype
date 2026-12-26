#include "parameters.h"

#include "project.h"

#include <QCoreApplication>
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
        for (const auto &name : view[QLatin1StringView("unknown")].toArray())
            result.unknown << name.toString();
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

QList<ParameterShown::Use> usesFrom(const QJsonObject &read) {
    QList<ParameterShown::Use> uses;
    for (const auto &place : read[QLatin1StringView("uses")].toArray()) {
        const auto use = place.toObject();
        uses.append({use[QLatin1StringView("kind")].toString() == QLatin1StringView("parameter"), use[QLatin1StringView("id")].toString(),
                     use[QLatin1StringView("name")].toString(), use[QLatin1StringView("field")].toString(),
                     use[QLatin1StringView("part")].toString(), use[QLatin1StringView("label")].toString()});
    }
    return uses;
}

QJsonArray rowsOf(const Project &project, QLatin1StringView list) {
    return QJsonDocument::fromJson(project.query(QStringLiteral("parameters")).value_or(QByteArray()))[list].toArray();
}

/** The scope in which the names of a formula are looked up, for what has the formula. */
QString scopeFor(const Project &project, const QList<ParameterShown> &parameters, const QString &owner) {
    for (const auto &parameter : parameters)
        if (parameter.id == owner) // a setting of a library part is worked out from what its users have
            return parameter.exposed ? QString(PROJECT_SCOPE) : parameter.scope;
    for (const auto &part : project.parts())
        if (part.id == owner || std::any_of(part.features.begin(), part.features.end(), [&](const auto &one) { return one.id == owner; }))
            return part.id;
    return PROJECT_SCOPE;
}

} // namespace

QList<ParameterShown> readParameters(const Project &project) {
    QList<ParameterShown> all;
    for (const auto &entry : rowsOf(project, QLatin1StringView("parameters"))) {
        const auto read = entry.toObject();
        ParameterShown parameter;
        parameter.id = read[QLatin1StringView("id")].toString();
        parameter.name = read[QLatin1StringView("name")].toString();
        parameter.text = read[QLatin1StringView("text")].toString();
        parameter.kind = read[QLatin1StringView("kind")].toString();
        parameter.result = resultFrom(read[QLatin1StringView("result")].toObject(), project, parameter.text);
        parameter.uses = usesFrom(read);
        parameter.scope = read[QLatin1StringView("scope")].toString();
        parameter.group = read[QLatin1StringView("group")].toString();
        parameter.exposed = read[QLatin1StringView("exposed")].toBool();
        parameter.last = read[QLatin1StringView("last")].toString();
        parameter.hides = read[QLatin1StringView("hides")].toString();
        all.append(parameter);
    }
    return all;
}

bool isOfStock(const ParameterShown &value) { return value.name.startsWith(QLatin1StringView("stock.")); }

QList<ParameterShown> readOutsideValues(const Project &project) {
    QList<ParameterShown> all;
    for (const auto &entry : rowsOf(project, QLatin1StringView("outside"))) {
        const auto read = entry.toObject();
        ParameterShown value;
        value.id = read[QLatin1StringView("id")].toString();
        value.name = read[QLatin1StringView("name")].toString();
        value.result = resultFrom(read[QLatin1StringView("result")].toObject(), project, {});
        value.kind = value.result.kind;
        value.text = value.result.shown;
        value.uses = usesFrom(read);
        value.scope = read[QLatin1StringView("part")].toString();
        const auto source = read[QLatin1StringView("source")].toObject();
        value.source = source[QLatin1StringView("name")].toString();
        value.sourceId = source[QLatin1StringView("id")].toString();
        all.append(value);
    }
    return all;
}

QList<NameShown> namesFor(const Project &project, const QString &owner) {
    const auto parameters = readParameters(project);
    const auto scope = scopeFor(project, parameters, owner);
    QList<NameShown> own, common, settings;
    for (const auto &parameter : parameters) {
        if (parameter.scope == scope)
            own.append({parameter.name, parameter});
        else if (parameter.scope == PROJECT_SCOPE)
            common.append({parameter.name, parameter});
        if (parameter.exposed)
            for (const auto &part : project.parts())
                if (part.id == parameter.scope)
                    settings.append({part.name + QLatin1Char('.') + parameter.name, parameter});
    }
    common.removeIf([&](const NameShown &one) {
        return std::any_of(own.begin(), own.end(), [&](const auto &nearer) { return nearer.name.compare(one.name, Qt::CaseInsensitive) == 0; });
    });
    auto all = own + common + settings;
    for (const auto &value : readOutsideValues(project))
        if (value.kind != QLatin1StringView("text") && // a name is no value for a formula
            (value.scope == scope || (value.scope.isEmpty() && (!isOfStock(value) || scope == PROJECT_SCOPE)))) // in a part it is that of the part
            all.append({value.name, value});
    return all;
}

QString placeOf(const ParameterShown::Use &use) {
    return use.parameter ? QCoreApplication::translate("ValueField", "%1, a parameter").arg(use.name) : use.name + QLatin1Char(' ') + (use.label.isEmpty() ? use.field : use.label);
}

FormulaResult readFormula(const Project &project, const QString &formula, const QString &kind, const QString &owner,
                          const QList<NewParameter> &create) {
    QJsonObject arguments{{QStringLiteral("formula"), formula}};
    if (!create.isEmpty())
        arguments[QStringLiteral("create")] = createArgument(create);
    if (!kind.isEmpty())
        arguments[QStringLiteral("kind")] = kind;
    if (!owner.isEmpty()) {
        const auto parameters = readParameters(project);
        const bool parameter = std::any_of(parameters.begin(), parameters.end(), [&](const auto &one) { return one.id == owner; });
        arguments[parameter ? QStringLiteral("parameter") : QStringLiteral("owner")] = owner;
    }
    QString reason;
    const auto view = project.query(QStringLiteral("expression"), QJsonDocument(arguments).toJson(QJsonDocument::Compact), &reason);
    if (!view) {
        FormulaResult result;
        result.reason = reason;
        return result;
    }
    return resultFrom(QJsonDocument::fromJson(*view).object(), project, formula);
}

QJsonArray createArgument(const QList<NewParameter> &parameters) {
    QJsonArray all;
    for (const auto &parameter : parameters) {
        QJsonObject one{{QStringLiteral("name"), parameter.name}, {QStringLiteral("formula"), parameter.formula}};
        if (!parameter.kind.isEmpty())
            one[QStringLiteral("kind")] = parameter.kind;
        all.append(one);
    }
    return all;
}

QList<NewParameter> kindsOfUnknown(const Project &project, const QString &formula, const QString &kind, const QString &owner,
                                   FormulaResult &why) {
    const auto names = readFormula(project, formula, kind, owner).unknown;
    if (names.isEmpty())
        return {};
    const auto yesNo = QStringLiteral("yes_no"), number = QStringLiteral("number");
    // First all of the kind that the field takes; then some of them numbers, as in "pitch * count".
    const auto first = kind.isEmpty() ? QString() : kind, other = kind == number || kind == yesNo ? QStringLiteral("length") : number;
    constexpr qsizetype MOST = 4;
    const unsigned ways = 1U << std::min(names.size(), MOST);
    for (unsigned way = 0; way < ways; ++way) {
        QList<NewParameter> tried;
        for (qsizetype i = 0; i < names.size(); ++i) {
            const auto &of = i < MOST && (way >> i & 1U) ? other : first;
            tried.append({names[i], of == yesNo ? QStringLiteral("yes") : QStringLiteral("1.37"), of});
        }
        auto result = readFormula(project, formula, kind, owner, tried);
        if (way == 0)
            why = result;
        if (!result.reason.isEmpty())
            continue;
        why = {};
        for (auto &parameter : tried)
            parameter.formula.clear();
        return tried;
    }
    return {};
}

QString whyNotYet(const FormulaResult &result) {
    const auto &names = result.unknown;
    if (names.isEmpty() || !result.reason.contains(names.first()))
        return result.reason;
    return names.size() == 1 ? QCoreApplication::translate("ValueField", "%1 is not a parameter yet. Press Enter to make it, or pick another name").arg(names.first())
                             : QCoreApplication::translate("ValueField", "%1 are not parameters yet. Press Enter to make them")
                                   .arg(names.join(QCoreApplication::translate("ValueField", " and ")));
}

QString suggestedName(const Project &project, const QString &label) {
    QString name;
    for (const auto letter : label.normalized(QString::NormalizationForm_KD).toLower()) {
        if ((letter >= QLatin1Char('a') && letter <= QLatin1Char('z')) || (!name.isEmpty() && letter >= QLatin1Char('0') && letter <= QLatin1Char('9')))
            name += letter;
        else if (!letter.isMark() && !name.isEmpty() && !name.endsWith(QLatin1Char('_')))
            name += QLatin1Char('_');
    }
    while (name.endsWith(QLatin1Char('_')))
        name.chop(1);
    if (name.isEmpty())
        name = QStringLiteral("size");
    const auto all = readParameters(project);
    const auto isTaken = [&](const QString &one) {
        return std::any_of(all.begin(), all.end(), [&](const auto &other) { return other.name.compare(one, Qt::CaseInsensitive) == 0; });
    };
    auto free = name;
    for (int i = 2; isTaken(free); ++i)
        free = name + QLatin1Char('_') + QString::number(i);
    return free;
}

QStringList namesIn(const QString &formula, const QList<NameShown> &names) {
    static const QRegularExpression word(QStringLiteral("[\\p{L}_][\\p{L}\\p{M}\\p{N}_]*(?:\\.[\\p{L}_][\\p{L}\\p{M}\\p{N}_]*)?"));
    QStringList found;
    for (const auto &match : word.globalMatch(formula)) {
        const auto name = match.captured();
        if (!found.contains(name) && std::any_of(names.begin(), names.end(), [&](const auto &one) { return one.name == name; }))
            found << name;
    }
    return found;
}

QString bare(const QString &formula) {
    const auto text = formula.trimmed();
    return text.startsWith(QLatin1Char('=')) ? text.mid(1).trimmed() : text;
}

bool isPlainNumber(const QString &formula) {
    static const QRegularExpression number(QStringLiteral("^[-+]?[\\d.,]+([ ]+\\d+)?(\\s*/\\s*\\d+)?$"));
    return number.match(formula).hasMatch();
}

bool isNumber(const QString &formula) {
    static const QRegularExpression unit(QStringLiteral("\\s*([\\p{L}°\"'′″]+)$"));
    auto number = formula;
    return isPlainNumber(number.remove(unit));
}

QString atRest(const QString &formula, const FormulaResult &result) {
    if (isPlainNumber(formula))
        return result.shown;
    return isNumber(formula) ? formula : formula + QStringLiteral(" = ") + result.shown;
}
