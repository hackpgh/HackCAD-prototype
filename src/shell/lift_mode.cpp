#include "lift_mode.h"

#include "assembly_work.h"
#include "library_rail.h"
#include "lift_checks.h"
#include "lift_panel.h"
#include "project.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QBoxLayout>
#include <QJsonArray>

#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

LiftMode::LiftMode(const ModeHost &host, AssemblyWork &work, LiftChecks &checks, QObject *parent)
    : AssemblyTool(host, work, new LiftPanel(host.properties.parentWidget()), parent), m_panel(static_cast<LiftPanel *>(&shownPanel())), m_checks(checks),
      m_library(host.library) {
    connect(&checks, &LiftChecks::changed, this, &LiftMode::look);
    connect(m_panel, &LiftPanel::replaceWanted, this, &LiftMode::replace);
    connect(m_panel, &LiftPanel::weighed, this, &LiftMode::weigh);
}

bool LiftMode::isMechanism(const QString &instance) const { return !m_checks.of(instance).isEmpty(); }

void LiftMode::open(const QString &instance) {
    m_offered.clear();
    m_instance = instance;
    m_said.clear();
    m_panel->refuse({});
    if (isInUse())
        return tryIt();
    const auto chosen = m_work.chosen();
    begin();
    m_work.setExact(false); // nothing is picked here
    m_work.choose(chosen);
}

void LiftMode::offer(const QString &instance) {
    m_offered = instance;
    look();
}

/** The checks changed. */
void LiftMode::look() {
    if (!m_offered.isEmpty() && m_checks.isCurrent()) {
        const auto instance = std::exchange(m_offered, {});
        if (isMechanism(instance))
            emit wanted(instance);
    }
    if (isInUse())
        tryIt();
}

void LiftMode::tryIt() {
    const auto check = m_checks.of(m_instance);
    if (check.isEmpty() && m_checks.isCurrent())
        return close();
    LiftPanel::Shown shown;
    shown.check = check;
    shown.isCurrent = m_checks.isCurrent();
    shown.isPounds = m_project.units().id != "mm"_L1;
    shown.canReplace = m_library.parts() != nullptr;
    QStringList ids;
    for (const auto &one : check["unknownParts"_L1].toArray()) // those that need it come first
        ids << one.toString();
    for (const auto &one : check["counted"_L1].toArray())
        ids << one["part"_L1].toString();
    ids.removeDuplicates();
    for (const auto &id : std::as_const(ids))
        if (const auto *part = m_work.list().source(id))
            shown.parts.append({id, part->name});
    m_panel->show(shown);
    if (const auto &words = m_panel->spoken(); !words.isEmpty() && words != std::exchange(m_said, words)) { // A1
        QAccessibleAnnouncementEvent event(m_panel, words);
        QAccessible::updateAccessibility(&event);
    }
}

/** The mechanism may be gone, as by undo. */
void LiftMode::follow() {
    if (!m_work.list().instance(m_instance))
        close();
    else
        tryIt();
}

void LiftMode::forget() {
    m_instance.clear();
    m_said.clear();
}

bool LiftMode::accept() {
    close();
    return true;
}

void LiftMode::replace() {
    const auto check = m_checks.of(m_instance);
    const auto parts = m_library.parts();
    if (!m_checks.isCurrent() || !parts)
        return;
    const auto suggestion = check["suggestion"_L1].toObject();
    QJsonObject library{{"file"_L1, parts->file(suggestion["id"_L1].toString())}};
    if (const auto size = suggestion["size"_L1].toString(); !size.isEmpty())
        library.insert("size"_L1, size);
    if (run(u"swap_mechanisms"_s, {{"instances"_L1, check["instances"_L1]}, {"library"_L1, library}}))
        m_panel->refuse({});
    follow();
}

void LiftMode::weigh(const QString &part, double kg) {
    QJsonObject args{{"part"_L1, part}};
    args.insert(kg > 0 ? "kg"_L1 : "clear"_L1, kg > 0 ? QJsonValue(kg) : QJsonValue(true));
    if (run(u"set_weight"_s, args))
        m_panel->refuse({});
    follow();
}

std::optional<QString> LiftMode::name() const { return isInUse() ? std::optional(tr("Lift mechanism")) : std::nullopt; }
