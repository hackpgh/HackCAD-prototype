#include "saw_library.h"

#include "settings.h"

#include <hackcad/hc_api.h>

#include <QJsonArray>
#include <QJsonDocument>

#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

Saw Saw::from(const QJsonObject &read) {
    return {read["id"_L1].toString(), read["name"_L1].toString(), read["kerf"_L1].toDouble(), read["keepGrain"_L1].toBool(true)};
}

QJsonObject Saw::copy() const {
    QJsonObject copy{{u"name"_s, name}, {u"kerf"_s, kerf}, {u"keepGrain"_s, keepsGrain}};
    if (!id.isEmpty())
        copy.insert(u"id"_s, id);
    return copy;
}

SawLibrary::SawLibrary(const Settings &settings, QObject *parent)
    : QObject(parent), m_settings(settings), m_saw(read({})), // without a folder no file is read
      m_reading([](const QString &space, const JobToken &) { return read(space); },
                [this](const QString &space) { return space == m_settings.spaceFolder(); },
                [this](const QString &, Saw saw) {
                    if (saw == m_saw || saw.name.isEmpty())
                        return;
                    m_saw = std::move(saw);
                    emit changed();
                }) {}

void SawLibrary::readAgain() { m_reading.start(m_settings.spaceFolder()); }

/** The table saw as a space folder has it, or the built-in one. */
Saw SawLibrary::read(const QString &space) {
    const std::unique_ptr<hc_saw_profiles, decltype(&hc_free_saw_profiles)> saws(hc_load_saw_profiles(space.toUtf8().constData()), &hc_free_saw_profiles);
    if (!saws)
        return {};
    const auto profiles = QJsonDocument::fromJson(hc_saw_profiles_text(saws.get())).object()["profiles"_L1].toArray();
    for (const auto &profile : profiles)
        if (profile["id"_L1] == "table-saw"_L1)
            return Saw::from(profile.toObject());
    return {};
}
