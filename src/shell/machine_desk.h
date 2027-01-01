/**
 * @file
 * The machine setup in the CAM tab: it opens for a new machine or for one that is there (DLG-CAM-04 I1).
 */
#pragma once

#include "machine_setup_dialog.h"
#include "post_dialog.h"

#include <QObject>
#include <QPointer>
#include <QString>

#include <functional>

class MachineLibrary;
struct ModeHost;

/** Opens the dialog and has the libraries read again after it wrote a file. */
class MachineDesk : public QObject {
    Q_OBJECT
public:
    /** @param folder gives where files for a machine go unless the member says otherwise */
    MachineDesk(const ModeHost &host, MachineLibrary &machines, std::function<QString()> folder, QObject *parent);
    ~MachineDesk() override;

    /** Opens the setup of a machine; of a new one when the ID is empty. */
    void open(const QString &machine);

    bool isRunning() const { return m_dialog && m_dialog->isBusy(); }
    /** What is open; null for nothing. */
    MachineSetupDialog *dialog() const { return m_dialog; }
    /** Asks this instead of the system; for tests. */
    void setWork(PostDialog::Work work) { m_work = std::move(work); }

signals:
    /** The dialog was closed, and this machine was kept in it. */
    void kept(const QString &machine);

private:
    const ModeHost &m_host; ///< Of the mode this belongs to.
    MachineLibrary &m_machines;
    std::function<QString()> m_folder;
    PostDialog::Work m_work = PostDialog::systemWork();
    QPointer<MachineSetupDialog> m_dialog;
};
