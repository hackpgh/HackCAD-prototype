#include "machine_desk.h"

#include "library_space.h"
#include "machine_library.h"
#include "settings.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <functional>
#include <memory>
#include <utility>

MachineDesk::MachineDesk(const ModeHost &host, MachineLibrary &machines, std::function<QString()> folder, QObject *parent) : QObject(parent), m_host(host), m_machines(machines), m_folder(std::move(folder)) {}

MachineDesk::~MachineDesk() {
    delete m_dialog.data(); // the window may be deleting it already
}

// trace: DLG-CAM-04.I1
void MachineDesk::open(const QString &machine) {
    const auto *known = m_machines.find(machine);
    if (!machine.isEmpty() && !known)
        return;
    delete m_dialog.data();
    MachineSetupDialog::Subject subject{.machine = known ? known->read : QJsonObject(), .machines = {}, .folder = m_folder()};
    for (const auto &one : m_machines.machines())
        subject.machines << one.read;
    m_dialog = new MachineSetupDialog(std::move(subject), {.member = m_host.settings.memberFolder(), .space = m_host.settings.spaceFolder(), .who = LibrarySpace::who().trimmed()}, m_work, m_host.viewport.window());
    m_dialog->setAttribute(Qt::WA_DeleteOnClose);
    const auto last = std::make_shared<QString>();
    connect(m_dialog, &MachineSetupDialog::kept, this, [this, last](const QString &id) {
        *last = id;
        m_machines.readAgain();
    });
    connect(m_dialog, &QDialog::finished, this, [this, last] {
        if (!last->isEmpty())
            emit kept(*last);
    });
    m_dialog->open();
}
