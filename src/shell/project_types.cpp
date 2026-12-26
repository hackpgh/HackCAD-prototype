#include "project_types.h"
#include "space_approval.h"
#include "translations.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QThread>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>

ProjectTypes::ProjectTypes(const Settings &settings, QObject *parent)
    : QObject(parent), m_settings(settings), m_approval(new SpaceApproval(settings, this)), m_profiles(hc_load_profiles(nullptr)) {
    readTypes(QJsonDocument::fromJson(hc_profiles_text(m_profiles.get())).object());
    connect(&settings, &Settings::spaceFolderChanged, this, &ProjectTypes::reload);
    if (!settings.spaceFolder().isEmpty())
        reload();
}

ProjectTypes::~ProjectTypes() {
    for (auto *thread : findChildren<QThread *>())
        thread->wait();
}

void ProjectTypes::reload() {
    const auto folder = m_settings.spaceFolder();
    const auto result = std::make_shared<Profiles>();
    auto *thread = QThread::create([folder, result] { result->reset(hc_load_profiles(folder.toUtf8().constData())); });
    thread->setParent(this);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    // Only the last one counts: a slow folder may answer after the one that was chosen instead.
    connect(thread, &QThread::finished, this, [this, folder, result, number = ++m_reading] {
        if (number != m_reading)
            return;
        m_read = number;
        if (*result)
            take(folder, std::move(*result));
    });
    thread->start();
}

/** Keeps what the screens need of the types. */
void ProjectTypes::readTypes(const QJsonObject &json) {
    const auto named = [](const QJsonValue &list) {
        QList<Named> result;
        for (const auto &value : list.toArray())
            result << Named{value[QStringLiteral("id")].toString(), coreWords(value[QStringLiteral("name")].toString())};
        return result;
    };
    m_common = named(json[QStringLiteral("common")]);
    m_types.clear();
    for (const auto &value : json[QStringLiteral("types")].toArray()) {
        const auto type = value.toObject();
        m_types << Type{type[QStringLiteral("id")].toString(), coreWords(type[QStringLiteral("name")].toString()),
                        coreWords(type[QStringLiteral("summary")].toString()), type[QStringLiteral("units")].toString(),
                        named(type[QStringLiteral("toolbar")]), named(type[QStringLiteral("shelves")]),
                        named(type[QStringLiteral("templates")]), type[QStringLiteral("toolSets")].toVariant().toStringList(),
                        type[QStringLiteral("addable")].toVariant().toStringList(), type[QStringLiteral("basedOn")].toString()};
    }
    // Those of the space come after the built-in ones, in the order of the core.
    static const QStringList order{QStringLiteral("woodworking"), QStringLiteral("print3d"), QStringLiteral("electronics"),
                                   QStringLiteral("machining")};
    const auto place = [](const Type &type) { return size_t(order.indexOf(type.id)); }; // the largest number for -1
    std::stable_sort(m_types.begin(), m_types.end(), [&](const Type &a, const Type &b) { return place(a) < place(b); });

    m_toolSets.clear();
    for (const auto &value : json[QStringLiteral("toolSets")].toArray()) {
        const auto set = value.toObject();
        m_toolSets << ToolSet{set[QStringLiteral("id")].toString(), coreWords(set[QStringLiteral("name")].toString()),
                              coreWords(set[QStringLiteral("summary")].toString()), named(set[QStringLiteral("toolbar")]), named(set[QStringLiteral("shelves")])};
    }
}

const ProjectTypes::Type *ProjectTypes::type(const QString &id) const {
    const auto found = std::find_if(m_types.begin(), m_types.end(), [&](const Type &type) { return type.id == id; });
    return found == m_types.end() ? nullptr : &*found;
}

QString ProjectTypes::nameOf(const QString &id) const {
    const auto *found = type(id);
    return found ? found->name : id;
}

const ProjectTypes::ToolSet *ProjectTypes::toolSet(const QString &id) const {
    const auto found = std::find_if(m_toolSets.begin(), m_toolSets.end(), [&](const ToolSet &set) { return set.id == id; });
    return found == m_toolSets.end() ? nullptr : &*found;
}

/** Uses other types, and logs what is wrong with their files: each line once, however often they are read. */
void ProjectTypes::take(const QString &folder, Profiles profiles) {
    const auto json = QJsonDocument::fromJson(hc_profiles_text(profiles.get())).object();
    m_profiles = std::move(profiles);
    readTypes(json);
    m_unreachable = json[QStringLiteral("reached")].toBool() ? QString() : folder;
    m_faulty.clear();
    QStringList lines;
    if (!m_unreachable.isEmpty())
        lines << QStringLiteral("The space folder %1 can't be reached.").arg(folder);
    for (const auto &value : json[QStringLiteral("problems")].toArray()) {
        const auto problem = value.toObject();
        m_faulty << Faulty{problem[QStringLiteral("file")].toString(), problem[QStringLiteral("reason")].toString()};
        lines << QStringLiteral("%1 is ignored: %2").arg(m_faulty.last().file, m_faulty.last().reason);
    }
    for (const auto &note : json[QStringLiteral("notes")].toArray())
        lines << note.toString();
    for (const auto &line : lines) {
        if (!m_logged.contains(line))
            qWarning().noquote() << "Project types:" << line;
        m_logged.insert(line);
    }
    emit changed();
}
