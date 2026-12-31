/**
 * @file
 * What the panel of a link has for a pair of printed gears (SCR-MOTION-02 E6, E7).
 */
#pragma once

#include "apart_reader.h"
#include "assembly_links.h"
#include "widget_forwards.h"

#include <QJsonObject>
#include <QString>
#include <QWidget>

class GearDrive;
class Project;
class QMenu;
class WrappedLabel;

/**
 * Checks the teeth of a pair over a full turn beside the window, and keeps what came out until the pair is another one: then it says that
 * the check is out of date (R-MOT-004 C6). It also leads to the panel of the pair and to motors for either gear.
 */
class GearLinkBox : public QWidget {
    Q_OBJECT
public:
    explicit GearLinkBox(Project &project);

    /** Shows the pair of a link; the box hides itself for a link without one. */
    void load(const LinkList::Link &link);
    /** Where the motors come from; it must live longer. Without it there are none. */
    void setMotors(GearDrive &motors);
    /** Starts the check. */
    void check();
    bool isChecking() const { return m_reader.isRunning(); }
    /** What the check said, or that it is out of date. */
    QString said() const { return m_text; }

signals:
    /** The pair is to be changed. */
    void changeWanted(const QString &link);

private:
    void show();

    GearDrive *m_motors = nullptr;
    LinkList::Link m_link;
    QString m_text;
    QJsonObject m_result; ///< Of the last check of this link; empty without one.
    QPushButton *m_check, *m_change, *m_drive;
    QLabel *m_sign;
    WrappedLabel *m_said;
    QMenu *m_menu;
    ApartReader m_reader; ///< Last, so that it ends first.
};
