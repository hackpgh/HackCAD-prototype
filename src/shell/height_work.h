/**
 * @file
 * The work on the height map of a setup: what the core says about it, and the dialog that measures it (DLG-CAM-06, R-CAM-037).
 */
#pragma once

#include "apart_reader.h"
#include "height_dialog.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>

/** Reads the height map of the setup whose isolation is open, and has the dialog for it. It changes nothing in the project itself. */
class HeightWork : public QObject {
    Q_OBJECT
public:
    HeightWork(const ModeHost &host, QObject *parent);
    ~HeightWork() override;

    /** Another isolation is open. @param machine as its library has it */
    void begin(const QJsonObject &machine);
    /** The setup of the open isolation, as the job has it now. */
    void setSetup(const QString &setup);
    /** None is open any more. */
    void close();
    /** Asks the core again. */
    void ask();
    bool isReading() const { return m_reader.isRunning(); }
    /** Turns it on, which opens the dialog, or off. */
    void turn(bool isOn);
    void openDialog();
    /** Whether the last command came from the dialog, which then shows why it was not done. */
    bool refuse(const QString &reason);

    /** The dialog; null while it was never open. */
    HeightDialog *dialog() const { return m_dialog; }
    /** Replaces the file dialogs of the system. */
    void setWork(HeightDialog::Work work) { m_work = std::move(work); }

signals:
    /** The height map is to be changed by this command. */
    void wanted(const QString &command, const QJsonObject &args);
    /** What the core says about it, or nothing when none is open. */
    void mapRead(const QJsonObject &map);

private:
    HeightDialog::Work systemWork(const ModeHost &host);
    void take(const QJsonObject &map);
    /** Shows the dialog with the last view. */
    void present();

    QWidget &m_over;
    HeightDialog::Work m_work;
    QPointer<HeightDialog> m_dialog;
    QJsonObject m_machine, m_map;
    QString m_setup;
    bool m_opens = false, m_isFromDialog = false;
    bool m_isBehind = false; ///< The dialog changed the grid, and the view of the new one has not come yet.
    ApartReader m_reader; ///< Last, as it delivers to what is above.
};
