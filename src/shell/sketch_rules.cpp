#include "sketch_rules.h"

#include "sketch_command.h"
#include "sketch_geometry.h"

#include <QJsonDocument>
#include <QJsonObject>

#include <utility>

namespace {

QStringList strings(const QJsonValue &array) {
    QStringList out;
    for (const auto &value : array.toArray())
        out << value.toString();
    return out;
}

ShapeState stateNamed(const QString &name) {
    return name == QLatin1String("defined")     ? ShapeState::Defined
           : name == QLatin1String("conflict")  ? ShapeState::Conflict
           : name == QLatin1String("projected") ? ShapeState::Projected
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

} // namespace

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
    const bool hadRows = !m_rows.isEmpty();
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
        for (const auto &rule : std::as_const(row.rules))
            m_places.insert(rule, m_rows.size());
        m_rows << std::move(row);
    }
    if (!row(m_lit))
        light({});
    if (!row(m_chosen))
        choose({});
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
    if (std::exchange(m_chosen, rule) != rule)
        emit marked();
}

bool SketchRules::isLit(const QString &entity) const {
    for (const auto &id : {m_lit, m_chosen})
        if (const auto *one = row(id))
            for (const auto &item : one->items)
                if (item.entity == entity)
                    return true;
    return false;
}

bool SketchRules::add(const QString &type, const QList<SketchItem> &items) {
    clearClash();
    const QJsonObject args{{QStringLiteral("feature"), m_sketch}, {QStringLiteral("type"), type}, {QStringLiteral("items"), writeItems(items)}};
    if (m_project.execute(commandText(QStringLiteral("add_rule"), args, newId())))
        return true;
    auto why = m_project.problem();
    const auto text = m_project.query(QStringLiteral("sketch_rule"), QJsonDocument(args).toJson());
    for (const auto &rule : strings(QJsonDocument::fromJson(text.value_or(QByteArray())).object()[QLatin1String("rules")]))
        if (const auto *one = row(rule)) {
            m_clash << one->id();
            for (const auto &item : one->items)
                m_torn << item.entity;
        }
    if (!m_clash.isEmpty()) {
        why = tr("%1. Remove one of the rules in red, then try again").arg(why);
        emit changed();
    }
    emit said(why);
    return false;
}

QString SketchRules::conflict() const {
    QStringList texts;
    for (const auto &row : m_rows)
        if (row.conflict)
            texts << row.text;
    if (texts.isEmpty())
        return {};
    const auto more = texts.size() - 2;
    const auto named = QStringList(texts.mid(0, 2)).join(QStringLiteral(" · "));
    return more > 0 ? tr("Remove one of the rules in red, they fight: %1 · and %2 more").arg(named).arg(more)
                    : tr("Remove one of the rules in red, they fight: %1").arg(named);
}

QStringList SketchRules::freeEntities() const { return m_clash.isEmpty() ? m_free : QStringList(); }

void SketchRules::lockPosition(const QList<SketchItem> &items) {
    clearClash();
    const QJsonObject args{{QStringLiteral("feature"), m_sketch}, {QStringLiteral("items"), writeItems(items)}};
    if (!m_project.execute(commandText(QStringLiteral("lock_position"), args, newId())))
        emit said(m_project.problem());
}

void SketchRules::remove(const SketchRow &row) {
    const QJsonObject args{{QStringLiteral("feature"), m_sketch}, {QStringLiteral("rules"), QJsonArray::fromStringList(row.rules)}};
    if (!m_project.execute(commandText(QStringLiteral("remove_rules"), args, newId())))
        emit said(m_project.problem());
}

void SketchRules::hide(const SketchRow &row, bool hidden) {
    const QJsonObject args{
        {QStringLiteral("feature"), m_sketch}, {QStringLiteral("rules"), QJsonArray::fromStringList(row.rules)}, {QStringLiteral("hidden"), hidden}};
    if (!m_project.execute(commandText(QStringLiteral("hide_rules"), args, newId())))
        emit said(m_project.problem());
}

bool SketchRules::clearClash() {
    if (m_clash.isEmpty())
        return false;
    m_clash.clear();
    m_torn.clear();
    emit changed();
    return true;
}
