#include "sketch_rules.h"

#include "sketch_command.h"
#include "sketch_geometry.h"

#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>

#include <optional>
#include <utility>

namespace {

QStringList strings(const QJsonValue &array) {
    QStringList out;
    for (const auto &value : array.toArray())
        out << value.toString();
    return out;
}

ShapeState stateNamed(const QString &name) {
    return name == QLatin1String("defined")       ? ShapeState::Defined
           : name == QLatin1String("conflict")    ? ShapeState::Conflict
           : name == QLatin1String("projected")   ? ShapeState::Projected
           : name == QLatin1String("source lost") ? ShapeState::Lost
           : name == QLatin1String("reference")   ? ShapeState::Reference
                                                  : ShapeState::Free;
}

QList<SketchDirection> directions(const QJsonValue &array) {
    using Kind = SketchDirection::Kind;
    QList<SketchDirection> out;
    for (const auto &value : array.toArray()) {
        const auto kind = value[QLatin1String("kind")].toString();
        out << SketchDirection{kind == QLatin1String("move") ? Kind::Move : kind == QLatin1String("turn") ? Kind::Turn : Kind::Size,
                               readPoint(value[QLatin1String("at")])};
    }
    return out;
}

SketchRow readRow(const QJsonValue &value) {
    SketchRow row;
    row.rules = strings(value[QLatin1String("rules")]);
    row.type = value[QLatin1String("type")].toString();
    row.text = value[QLatin1String("text")].toString();
    row.size = value[QLatin1String("size")].toString();
    row.letter = value[QLatin1String("letter")].toString();
    for (const auto &item : value[QLatin1String("items")].toArray())
        row.items << SketchItem{item[QLatin1String("entity")].toString(), item[QLatin1String("at")].toString()};
    row.groups = strings(value[QLatin1String("groups")]);
    row.hidden = value[QLatin1String("hidden")].toBool();
    row.conflict = value[QLatin1String("conflict")].toBool();
    row.driving = value[QLatin1String("driving")].toBool(true);
    row.written = value[QLatin1String("written")].toString();
    row.label = value[QLatin1String("label")].toString();
    row.formula = value[QLatin1String("formula")].toString();
    row.flips = strings(value[QLatin1String("flips")]);
    return row;
}

QList<SketchQuestion::Way> waysIn(const QJsonObject &json) {
    QList<SketchQuestion::Way> ways;
    for (const auto &way : json[QLatin1String("ways")].toArray())
        ways << SketchQuestion::Way{strings(way[QLatin1String("rules")]), way[QLatin1String("removes")].toString(), way[QLatin1String("text")].toString(),
                                    way[QLatin1String("entities")].toArray()};
    return ways;
}

} // namespace

SketchRules::SketchRules(Project &project, QObject *parent)
    : QObject(parent), m_project(project),
      m_otherWays([](const OtherWays &asked, const JobToken &token) { return Project::readApart(*asked.apart, token.flag()); },
                  [this](const OtherWays &asked) { return m_question && asked.question == m_asked; },
                  [this](const OtherWays &asked, std::optional<QByteArray> text) { found(asked, text); }, QThread::LowPriority) {}

QJsonArray writeItems(const QList<SketchItem> &items) {
    QJsonArray out;
    for (const auto &item : items) {
        QJsonObject one{{QStringLiteral("entity"), item.entity}};
        if (!item.at.isEmpty())
            one.insert(QStringLiteral("at"), item.at);
        out << one;
    }
    return out;
}

void SketchRules::read(const QString &sketch) {
    m_sketch = sketch;
    const bool hadRows = !m_rows.isEmpty() || m_question;
    m_question.reset();
    m_otherWays.cancel();
    m_rows.clear();
    m_places.clear();
    m_names.clear();
    m_states.clear();
    m_directions.clear();
    m_shapes.clear();
    m_free.clear();
    m_sentence.clear();
    m_clash.clear();
    m_torn.clear();
    if (sketch.isEmpty()) {
        light({});
        choose({});
        if (hadRows)
            emit changed();
        return;
    }
    const auto text = m_project.query(QStringLiteral("sketch_rules"), QJsonDocument(QJsonObject{{QStringLiteral("sketch"), sketch}}).toJson());
    const auto json = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    for (const auto &entity : json[QLatin1String("entities")].toArray()) {
        const auto id = entity[QLatin1String("id")].toString();
        m_names.insert(id, entity[QLatin1String("name")].toString());
        const auto state = stateNamed(entity[QLatin1String("state")].toString());
        m_states.insert(id, state);
        if (state == ShapeState::Free)
            m_free << id;
        if (const auto ways = directions(entity[QLatin1String("directions")]); !ways.isEmpty())
            m_directions.insert(id, ways);
    }
    m_sentence = json[QLatin1String("sentence")].toString();
    for (const auto &shape : json[QLatin1String("shapes")].toArray())
        m_shapes << SketchFigure{shape[QLatin1String("name")].toString(), strings(shape[QLatin1String("entities")]), strings(shape[QLatin1String("edges")]),
                                strings(shape[QLatin1String("missing")]), directions(shape[QLatin1String("directions")]),
                                shape[QLatin1String("placed")].toBool()};
    if (json[QLatin1String("state")].toString() == QLatin1String("conflict"))
        m_free.clear(); // nobody knows what is free then
    for (const auto &value : json[QLatin1String("rows")].toArray()) {
        auto row = readRow(value);
        for (const auto &rule : std::as_const(row.rules))
            m_places.insert(rule, m_rows.size());
        m_rows << std::move(row);
    }
    QList<NameShown> known;
    for (auto &row : m_rows)
        if (!row.formula.isEmpty() && !isNumber(row.formula)) {
            if (known.isEmpty())
                known = namesFor(m_project, sketch);
            row.names = namesIn(row.formula, known);
        }
    if (!row(m_lit))
        light({});
    m_others.removeIf([this](const QString &rule) { return !row(rule); });
    if (!m_chosen.isEmpty() && !row(m_chosen)) {
        m_chosen = m_others.isEmpty() ? QString() : m_others.takeLast();
        emit marked();
    }
    emit changed();
}

const SketchRow *SketchRules::row(const QString &rule) const {
    const auto place = m_places.constFind(rule);
    return place == m_places.cend() ? nullptr : &m_rows.at(*place);
}

ShapeState SketchRules::stateOf(const QString &entity) const {
    return m_torn.contains(entity) ? ShapeState::Conflict : m_states.value(entity, ShapeState::Free);
}

void SketchRules::light(const QString &rule) {
    if (std::exchange(m_lit, rule) != rule)
        emit marked();
}

void SketchRules::choose(const QString &rule) {
    const bool wereMore = !std::exchange(m_others, {}).isEmpty();
    if (std::exchange(m_chosen, rule) != rule || wereMore)
        emit marked();
}

void SketchRules::chooseAlso(const QString &rule) {
    if (rule == m_chosen)
        m_chosen = m_others.isEmpty() ? QString() : m_others.takeLast();
    else if (!m_others.removeOne(rule)) {
        if (!m_chosen.isEmpty())
            m_others << m_chosen;
        m_chosen = rule;
    }
    emit marked();
}

QList<SketchRow> SketchRules::allChosen() const {
    QList<SketchRow> all;
    for (const auto &row : m_rows)
        if (isChosen(row.id()))
            all << row;
    return all;
}

bool SketchRules::isLit(const QString &entity) const {
    for (const auto &id : QStringList{m_lit, m_chosen} + m_others)
        if (const auto *one = row(id))
            for (const auto &item : one->items)
                if (item.entity == entity)
                    return true;
    return false;
}

bool SketchRules::add(const QString &type, const QList<SketchItem> &items, const std::optional<double> &value) {
    QJsonObject args{{QStringLiteral("type"), type}, {QStringLiteral("items"), writeItems(items)}};
    if (value)
        args.insert(QStringLiteral("value"), *value);
    return askAloud(QStringLiteral("add_rule"), args);
}

bool SketchRules::change(const QString &rule, double value) {
    return askAloud(QStringLiteral("change_rule"), {{QStringLiteral("rule"), rule}, {QStringLiteral("value"), value}});
}

QString SketchRules::change(const QString &rule, const QString &formula, const QList<NewParameter> &create) {
    QJsonObject args{{QStringLiteral("rule"), rule}, {QStringLiteral("value"), formula}};
    if (!create.isEmpty())
        args.insert(QStringLiteral("create"), createArgument(create));
    QString why;
    ask(QStringLiteral("change_rule"), std::move(args), why);
    return why;
}

QString SketchRules::addOffered(const QJsonObject &offer, const QString &formula, const QList<NewParameter> &create) {
    QJsonObject args;
    for (const auto *name : {"type", "items", "turned", "label", "measure"})
        if (const auto value = offer[QLatin1String(name)]; !value.isUndefined())
            args.insert(QLatin1String(name), value);
    if (!formula.isEmpty())
        args.insert(QStringLiteral("value"), formula);
    if (!create.isEmpty())
        args.insert(QStringLiteral("create"), createArgument(create));
    const auto before = m_places;
    m_drawn = offer[QLatin1String("drawn")].toObject();
    QString why;
    if (ask(QStringLiteral("add_rule"), std::move(args), why))
        for (const auto &row : std::as_const(m_rows))
            if (!before.contains(row.id()) && row.isDimension())
                sayMeasures(row.id());
    m_drawn = {};
    return why;
}

/** Says why a size that was to hold only measures, when it does. */
void SketchRules::sayMeasures(const QString &rule) {
    if (const auto *one = row(rule); one && !one->driving)
        emit said(tr("The other sizes give %1 already, so it only measures").arg(one->size));
}

void SketchRules::drive(const SketchRow &row, bool driving) {
    QJsonObject args{{QStringLiteral("rule"), row.id()}};
    if (driving)
        args.insert(QStringLiteral("value"), row.written);
    else
        args.insert(QStringLiteral("measure"), true);
    const auto rule = row.id();
    if (!driving)
        doAloud(QStringLiteral("change_rule"), args);
    else if (askAloud(QStringLiteral("change_rule"), args))
        sayMeasures(rule);
}

void SketchRules::switchRound(const SketchRow &row) {
    const bool isRadius = row.type == QLatin1String("radius");
    doAloud(QStringLiteral("restate_rule"), {{QStringLiteral("rule"), row.id()}, {QStringLiteral("type"), isRadius ? QStringLiteral("diameter") : QStringLiteral("radius")}});
}

void SketchRules::flip(const SketchRow &row, qsizetype flip) {
    doAloud(QStringLiteral("restate_rule"), {{QStringLiteral("rule"), row.id()}, {QStringLiteral("flip"), double(flip)}});
}

void SketchRules::placeLabel(const QString &rule, const std::optional<render::Vec2> &at) {
    QJsonObject args{{QStringLiteral("rule"), rule}};
    if (at)
        args.insert(QStringLiteral("at"), writePoint(*at));
    doAloud(QStringLiteral("place_label"), args);
}

QJsonArray SketchRules::placesOf(const QList<SketchRow> &sizes) const {
    QJsonArray places;
    for (const auto &row : sizes)
        places << QJsonObject{{QStringLiteral("feature"), m_sketch}, {QStringLiteral("field"), row.id()}};
    return places;
}

QString SketchRules::whyNotShared(const QList<SketchRow> &sizes) const {
    QString reason;
    const auto text = m_project.query(QStringLiteral("shared_size"), QJsonDocument(QJsonObject{{QStringLiteral("places"), placesOf(sizes)}}).toJson(), &reason);
    return text ? QJsonDocument::fromJson(*text).object()[QLatin1String("problem")].toString() : reason;
}

QString SketchRules::useParameter(const QList<SketchRow> &sizes, const QString &name, const QString &parameter) {
    keepOld();
    QJsonObject args{{QStringLiteral("places"), placesOf(sizes)}};
    if (parameter.isEmpty())
        args.insert(QStringLiteral("name"), name);
    else
        args.insert(QStringLiteral("parameter"), parameter);
    return m_project.execute(commandText(QStringLiteral("use_parameter"), args, newId())) ? QString() : m_project.problem();
}

/** Does a command that no rule can fight with, and says aloud why it can't be. */
void SketchRules::doAloud(const QString &command, QJsonObject args) {
    keepOld();
    args.insert(QStringLiteral("feature"), m_sketch);
    if (!m_project.execute(commandText(command, args, newId())))
        emit said(m_project.problem());
}

/** Asks, and says aloud why it can't be. */
bool SketchRules::askAloud(const QString &command, const QJsonObject &args) {
    QString why;
    const bool isDone = ask(command, args, why);
    if (!why.isEmpty())
        emit said(why);
    return isDone;
}

/** Does a command that adds or changes a rule, unless the rule fights others. `why` gets the reason when it cannot be. */
bool SketchRules::ask(const QString &command, QJsonObject args, QString &why) {
    keepOld();
    args.insert(QStringLiteral("feature"), m_sketch);
    QString reason;
    const auto text = m_project.query(QStringLiteral("sketch_clash"), QJsonDocument(args).toJson(), &reason);
    const auto json = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (!text || json.contains(QLatin1String("problem"))) {
        why = text ? json[QLatin1String("problem")].toString() : reason;
        return false;
    }
    if (json.isEmpty()) {
        const bool isDone = m_project.execute(commandText(command, args, newId()));
        if (!isDone)
            why = m_project.problem();
        return isDone;
    }
    SketchQuestion question;
    for (const auto &piece : json[QLatin1String("said")].toArray())
        question.said << SketchQuestion::Said{piece[QLatin1String("text")].toString(), strings(piece[QLatin1String("rules")])};
    question.ways = waysIn(json);
    question.looking = json[QLatin1String("more")].toBool();
    question.old = json[QLatin1String("old")].toString();
    question.measure = json[QLatin1String("measure")].toString();
    question.added = readRow(json[QLatin1String("added")]);
    question.drawn = m_drawn;
    question.changes = args.value(QLatin1String("rule")).toString();
    const auto tear = [this](const SketchRow &row) {
        for (const auto &item : row.items)
            m_torn << item.entity;
    };
    tear(question.added);
    for (const auto &rule : strings(json[QLatin1String("rules")]))
        if (const auto *one = row(rule)) {
            m_clash << one->id();
            tear(*one);
        }
    m_command = command;
    m_args = std::move(args);
    m_question = std::move(question);
    ++m_asked;
    if (m_question->looking)
        lookFurther(m_args);
    emit changed();
    emit marked(); // the hint bar and the status bar say something else
    return false;
}

/** Looks for all the ways out of the question beside the window, in the document as it is now, which does not change until it is answered. */
void SketchRules::lookFurther(const QJsonObject &args) {
    QString reason;
    if (auto apart = m_project.queryApart(QStringLiteral("sketch_clash_ways"), QJsonDocument(args).toJson(), &reason))
        m_otherWays.start({.question = m_asked, .apart = std::move(apart)});
    else {
        qWarning() << "The other ways out cannot be looked for:" << reason;
        m_question->looking = false; // the card has its first way, and says that there is none else
    }
}

/** Takes all the ways out, of which the card had the first. */
void SketchRules::found(const OtherWays &, const std::optional<QByteArray> &text) {
    auto ways = text ? waysIn(QJsonDocument::fromJson(*text).object()) : QList<SketchQuestion::Way>();
    if (ways.isEmpty())
        qWarning() << "The other ways out were not found."; // the first way stays
    else
        m_question->ways = std::move(ways);
    m_question->looking = false;
    emit waysFound();
}

/** Does the command of the question with one more argument, which makes it possible. */
void SketchRules::answer(const QString &name, const QJsonValue &value) {
    auto args = m_args;
    args.insert(name, value);
    if (m_project.execute(commandText(m_command, args, newId()))) // after which the rules were read again
        return;
    const auto why = m_project.problem();
    keepOld();
    emit said(why);
}

void SketchRules::keepNew(qsizetype way) {
    if (m_question && way >= 0 && way < m_question->ways.size())
        answer(QStringLiteral("remove"), QJsonArray::fromStringList(m_question->ways[way].rules));
}

void SketchRules::makeReference() {
    if (m_question && !m_question->measure.isEmpty())
        answer(QStringLiteral("measure"), true);
}

bool SketchRules::keepOld() {
    if (!m_question)
        return false;
    m_question.reset();
    m_otherWays.cancel();
    m_clash.clear();
    m_torn.clear();
    emit changed();
    emit marked();
    return true;
}

QString SketchRules::conflict() const {
    QStringList texts;
    if (m_question)
        texts << m_question->added.text;
    for (const auto &row : m_rows)
        if (isWrong(row) && !(m_question && row.id() == m_question->changes))
            texts << row.text;
    if (texts.isEmpty())
        return {};
    const auto more = texts.size() - 2;
    const auto named = QStringList(texts.mid(0, 2)).join(QStringLiteral(" · "));
    return more > 0 ? tr("Remove one of the rules in red, they fight: %1 · and %2 more").arg(named).arg(more)
                    : tr("Remove one of the rules in red, they fight: %1").arg(named);
}

QStringList SketchRules::freeEntities() const { return m_question ? QStringList() : m_free; }

void SketchRules::lockPosition(const QList<SketchItem> &items) {
    keepOld();
    const QJsonObject args{{QStringLiteral("feature"), m_sketch}, {QStringLiteral("items"), writeItems(items)}};
    if (!m_project.execute(commandText(QStringLiteral("lock_position"), args, newId())))
        emit said(m_project.problem());
}

void SketchRules::remove(const QList<SketchRow> &rows) {
    QStringList rules;
    for (const auto &row : rows)
        rules << row.rules;
    const QJsonObject args{{QStringLiteral("feature"), m_sketch}, {QStringLiteral("rules"), QJsonArray::fromStringList(rules)}};
    if (!m_project.execute(commandText(QStringLiteral("remove_rules"), args, newId())))
        emit said(m_project.problem());
}

void SketchRules::hide(const SketchRow &row, bool hidden) {
    const QJsonObject args{
        {QStringLiteral("feature"), m_sketch}, {QStringLiteral("rules"), QJsonArray::fromStringList(row.rules)}, {QStringLiteral("hidden"), hidden}};
    if (!m_project.execute(commandText(QStringLiteral("hide_rules"), args, newId())))
        emit said(m_project.problem());
}
