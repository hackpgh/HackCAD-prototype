#include "machine_library.h"

#include "settings.h"

#include <hackcad/hc_api.h>

#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>
#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

CamMachine CamMachine::from(const QJsonObject &read) {
    CamMachine machine{.id = read["id"_L1].toString(), .name = read["name"_L1].toString(), .isReady = read["ready"_L1].toBool(), .shortly = read["short"_L1].toString(), .missing = {}, .read = read};
    QStringList missing;
    for (const auto &one : read["blocking"_L1].toArray())
        missing << one["text"_L1].toString();
    machine.missing = missing.join(u", "_s);
    return machine;
}

MachineLibrary::MachineLibrary(const Settings &settings, QObject *parent)
    : QObject(parent), m_settings(settings), m_machines(read({})), // without folders no file is read
      m_reading([](const Folders &from, const JobToken &) { return read(from); }, [this](const Folders &from) { return from == folders(); },
                [this](const Folders &, QList<CamMachine> machines) {
                    if (machines != m_machines) {
                        m_machines = std::move(machines);
                        emit changed();
                    }
                    emit lookedUp();
                }) {
    connect(&settings, &Settings::spaceFolderChanged, this, &MachineLibrary::readAgain);
}

const CamMachine *MachineLibrary::find(const QString &id) const {
    const auto found = std::ranges::find(m_machines, id, &CamMachine::id);
    return found == m_machines.end() ? nullptr : &*found;
}

void MachineLibrary::readAgain() { m_reading.start(folders()); }

MachineLibrary::Folders MachineLibrary::folders() const { return {.space = m_settings.spaceFolder(), .member = m_settings.memberFolder()}; }

QList<CamMachine> MachineLibrary::read(const Folders &folders) {
    const std::unique_ptr<hc_machines, decltype(&hc_free_machines)> machines(hc_load_machines(folders.space.toUtf8().constData(), folders.member.toUtf8().constData()),
                                                                            &hc_free_machines);
    QList<CamMachine> result;
    if (!machines)
        return result;
    for (const auto &one : QJsonDocument::fromJson(hc_machines_text(machines.get())).object()["machines"_L1].toArray())
        result << CamMachine::from(one.toObject());
    return result;
}
