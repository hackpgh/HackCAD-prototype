#include "assembly_list.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <array>
#include <cstddef>

namespace {

using Qt::StringLiterals::operator""_L1;

/** Why the source of a missing one cannot be shown, in the language of the member. */
QString missingWords(const QJsonObject &one) {
    if (one["missing"_L1].toString().isEmpty())
        return {};
    const auto kind = one["kind"_L1].toString();
    return kind == "part"_L1 || kind == "assembly"_L1
               ? QCoreApplication::translate("AssemblyList", "The part that it places is no longer in the project.")
               : QCoreApplication::translate("AssemblyList", "What it places is not in the project, or this version of HackCAD cannot show it.");
}

} // namespace

AssemblyList AssemblyList::read(const QByteArray &answer) {
    const auto all = QJsonDocument::fromJson(answer).object();
    AssemblyList list;
    for (const auto &value : all["instances"_L1].toArray()) {
        const auto one = value.toObject();
        list.m_byId.insert(one["id"_L1].toString(), list.instances.size());
        list.instances << Instance{.id = one["id"_L1].toString(), .name = one["name"_L1].toString(), .parent = one["parent"_L1].toString(),
                                   .kind = one["kind"_L1].toString(), .source = one["source"_L1].toString(), .mode = one["mode"_L1].toString(),
                                   .missing = missingWords(one), .hidden = one["hidden"_L1].toBool(),
                                   .still = one["still"_L1].toBool(), .at = placementIn(one["at"_L1])};
    }
    for (const auto &value : all["assemblies"_L1].toArray()) {
        const auto one = value.toObject();
        list.groups.insert(one["id"_L1].toString(), {.name = one["name"_L1].toString(), .parts = one["parts"_L1].toInt()});
    }
    for (const auto &value : all["sources"_L1].toArray()) {
        const auto one = value.toObject();
        list.m_sourceById.insert(one["part"_L1].toString(), list.sources.size());
        list.sources << Source{.part = one["part"_L1].toString(), .name = one["name"_L1].toString(), .process = one["process"_L1].toString(),
                               .bodies = one["bodies"_L1].toVariant().toStringList()};
    }
    for (const auto &value : all["placed"_L1].toArray()) {
        const auto one = value.toObject();
        list.places << Place{.path = one["path"_L1].toString(), .source = one["source"_L1].toString(), .at = placementIn(one["at"_L1]),
                             .missing = one["missing"_L1].toBool(), .hidden = one["hidden"_L1].toBool()};
    }
    return list;
}

const AssemblyList::Instance *AssemblyList::instance(const QString &path) const {
    const auto found = m_byId.constFind(lastOf(path));
    return found == m_byId.constEnd() ? nullptr : &instances[*found];
}

const AssemblyList::Source *AssemblyList::source(const QString &part) const {
    const auto found = m_sourceById.constFind(part);
    return found == m_sourceById.constEnd() ? nullptr : &sources[*found];
}

QList<const AssemblyList::Instance *> AssemblyList::in(const QString &group) const {
    QList<const Instance *> found;
    for (const auto &one : instances)
        if (one.parent == group)
            found << &one;
    return found;
}

QString AssemblyList::groupAt(const QString &path) const {
    const auto *one = instance(path);
    return one && one->isGroup() ? one->source : QString();
}

render::Placement AssemblyList::placementOf(const QString &path) const {
    render::Placement all;
    for (const auto &id : path.split(u'/', Qt::SkipEmptyParts))
        if (const auto *one = instance(id))
            all = all.then_inside(one->at);
    return all;
}

QString AssemblyList::parentOf(const QString &path) { return path.contains(u'/') ? path.section(u'/', 0, -2) : QString(); }

QString AssemblyList::lastOf(const QString &path) { return path.section(u'/', -1); }

QString AssemblyList::join(const QString &path, const QString &instance) { return path.isEmpty() ? instance : path + u'/' + instance; }

QString AssemblyList::unitIn(const QString &path, const QString &open) {
    if (open.isEmpty())
        return path.section(u'/', 0, 0);
    if (!path.startsWith(open + u'/'))
        return {};
    return path.left(open.size() + 1) + path.mid(open.size() + 1).section(u'/', 0, 0);
}

render::Placement placementIn(const QJsonValue &value) {
    std::array<double, 12> numbers{1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
    const auto list = value.toArray();
    for (std::size_t i = 0; i < numbers.size() && qsizetype(i) < list.size(); ++i)
        numbers[i] = list[qsizetype(i)].toDouble();
    return render::Placement::of(numbers);
}

QJsonArray numbersOf(const render::Placement &at) {
    QJsonArray numbers;
    for (const double number : at.turn)
        numbers.append(number);
    for (const double number : {at.shift.x, at.shift.y, at.shift.z})
        numbers.append(number);
    return numbers;
}
