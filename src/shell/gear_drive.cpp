#include "gear_drive.h"

#include "assembly_work.h"
#include "length_field.h"
#include "library_parts.h"
#include "library_rail.h"
#include "project.h"

#include <QActionGroup>
#include <QJsonObject>
#include <QMenu>

using namespace Qt::StringLiterals;

namespace {

/** How far a motor can move in its holes, in mm: not at all, enough for a printed pair, and more. */
constexpr double MOVEMENTS[] = {0, 1.5, 3};

} // namespace

GearDrive::GearDrive(Project &project, AssemblyWork &work, LibraryRail &library, QObject *parent)
    : QObject(parent), m_project(project), m_work(work), m_library(library) {}

void GearDrive::addTo(QMenu &menu, const QString &path) {
    const auto instance = AssemblyList::lastOf(path);
    for (const auto *mate : m_work.mates().of(instance))
        if (mate->moving.instance == instance && m_work.links().gearsOn(mate->id)) {
            auto *motors = menu.addMenu(tr("Drive this gear"));
            motors->setObjectName(u"gear-drive"_s);
            return fill(*motors, mate->id);
        }
}

void GearDrive::fill(QMenu &menu, const QString &mate) {
    menu.clear();
    menu.setToolTipsVisible(true);
    const auto *link = m_work.links().gearsOn(mate);
    if (link && link->gears->motors.contains(mate)) {
        menu.addAction(tr("It has a motor already"))->setEnabled(false);
        return;
    }
    if (const auto parts = m_library.parts())
        for (const auto *id : MOTORS)
            if (const auto *part = parts->part(QString::fromLatin1(id))) {
                auto *action = menu.addAction(QString(part->name).replace(u'&', u"&&"_s), this, [this, mate, motor = part->id] { drive(mate, motor); });
                action->setObjectName(u"gear-motor-"_s + part->id);
                action->setToolTip(tr("Puts it on the axis of the gear, with its holes, and gives the gear a bore for its shaft"));
            }
    if (menu.isEmpty())
        menu.addAction(tr("The library is still being read"))->setEnabled(false);
    menu.addSeparator();
    auto *side = menu.addAction(tr("On the side of the gear"));
    side->setObjectName(u"gear-motor-side"_s);
    side->setCheckable(true);
    side->setChecked(m_isOnGearSide);
    side->setToolTip(tr("Otherwise it goes under the part that carries the gear, away from the teeth. On the side of the gear it needs a holder of its own."));
    connect(side, &QAction::toggled, this, [this](bool isOn) { m_isOnGearSide = isOn; });
    auto *room = menu.addMenu(tr("Room to move"));
    room->setObjectName(u"gear-motor-room"_s);
    room->setToolTipsVisible(true);
    auto *one = new QActionGroup(room);
    for (const double movement : MOVEMENTS) {
        const auto length = exactLength(m_project, movement);
        auto *action = room->addAction(movement > 0 ? tr("± %1, along the line between the gears").arg(length) : tr("None: round holes"));
        action->setObjectName(u"gear-motor-room-%1"_s.arg(movement));
        action->setToolTip(tr("Long holes let the motor be pushed until the teeth run well"));
        action->setCheckable(true);
        action->setChecked(movement == m_movement);
        one->addAction(action);
        connect(action, &QAction::triggered, this, [this, movement] { m_movement = movement; });
    }
}

bool GearDrive::drive(const QString &mate, const QString &motor) {
    const auto parts = m_library.parts();
    const QJsonObject its{{"file"_L1, parts ? parts->file(motor) : QString()}};
    const bool isDone = m_work.run(u"drive_gear"_s, {{"mate"_L1, mate}, {"motor"_L1, its}, {"side"_L1, m_isOnGearSide ? "gear"_L1 : "away"_L1}, {"movement"_L1, m_movement}});
    m_why = isDone ? QString() : m_project.problem();
    emit done(m_why);
    return isDone;
}
