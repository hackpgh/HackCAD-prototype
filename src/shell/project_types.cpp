#include "project_types.h"

#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QThread>

#include <utility>

ProjectTypes::ProjectTypes(const Settings &settings, QObject *parent)
    : QObject(parent), m_settings(settings), m_profiles(hc_load_profiles(nullptr)) {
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
        if (number == m_reading && *result)
            take(folder, std::move(*result));
    });
    thread->start();
}

/** Uses other types, and logs what is wrong with their files: each line once, however often they are read. */
void ProjectTypes::take(const QString &folder, Profiles profiles) {
    const auto json = QJsonDocument::fromJson(hc_profiles_text(profiles.get())).object();
    m_profiles = std::move(profiles);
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
