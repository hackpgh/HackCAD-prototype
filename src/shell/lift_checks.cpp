#include "lift_checks.h"

#include "assembly_work.h"
#include "library_rail.h"
#include "project.h"

#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int RETRY_MS = 30; ///< How long it waits for a rebuild before it looks again.

} // namespace

LiftChecks::LiftChecks(Project &project, AssemblyWork &work, LibraryRail &library, QObject *parent)
    : QObject(parent), m_project(project), m_work(work), m_library(library),
      m_reader(project, u"lift_checks"_s, [this](const QJsonObject &answer) { take(answer); }) {
    m_soon.setSingleShot(true);
    connect(&m_soon, &QTimer::timeout, this, &LiftChecks::ask);
    connect(&project, &Project::opened, this, [this] {
        m_checks = {};
        spoil();
    });
    connect(&project, &Project::changed, this, &LiftChecks::spoil);
    connect(&project, &Project::bodiesChanged, this, &LiftChecks::spoil);
    connect(&project, &Project::rebuildMoved, this, &LiftChecks::spoil);
    connect(&project, &Project::unitsChanged, this, &LiftChecks::spoil);
    connect(&work, &AssemblyWork::listChanged, this, &LiftChecks::spoil); // also when Assembly is shown
    connect(&library, &LibraryRail::read, this, &LiftChecks::spoil);      // others may fit better now
}

QJsonObject LiftChecks::of(const QString &instance) const {
    for (const auto &check : m_checks)
        if (check["instances"_L1].toArray().contains(instance))
            return check.toObject();
    return {};
}

QString LiftChecks::titleOf(const QJsonObject &check) {
    const auto result = check["result"_L1].toString();
    if (result == "good"_L1)
        return tr("Good match");
    if (result == "poor"_L1)
        return tr("Too light");
    if (result == "bad"_L1)
        return check["most"_L1].toDouble() > check["to"_L1].toDouble() ? tr("Too heavy") : tr("Much too light");
    return check["unknown"_L1].toArray().isEmpty() ? tr("Not clear") : tr("Weight unknown");
}

void LiftChecks::spoil() {
    m_reader.cancel();
    const bool wasCurrent = std::exchange(m_isCurrent, false);
    if (m_work.isShown())
        m_soon.start(0);
    if (wasCurrent && !m_checks.isEmpty())
        emit changed();
}

void LiftChecks::ask() {
    if (!m_work.isShown())
        return;
    if (m_work.list().instances.isEmpty())
        return take({{"checks"_L1, QJsonArray()}});
    if (m_project.rebuild().isRunning || m_project.rebuildWaits())
        return m_soon.start(RETRY_MS);
    QJsonObject args;
    if (const auto parts = m_library.parts()) {
        QJsonArray choices;
        for (const auto &part : parts->parts())
            if (!part.spring.isEmpty())
                choices.append(part.spring);
        args.insert("choices"_L1, choices);
    }
    if (!m_reader.read(args))
        m_soon.start(RETRY_MS);
}

void LiftChecks::take(const QJsonObject &answer) {
    const auto before = m_checks;
    if (answer["checks"_L1].isArray()) {
        m_checks = answer["checks"_L1].toArray();
    } else { // the core failed: no old result may stand for the assembly as it is now
        QJsonArray none;
        for (const auto &one : before) {
            auto check = one.toObject();
            check["result"_L1] = u"none"_s;
            check["words"_L1] = tr("The weight could not be worked out.");
            for (const auto key : {"least"_L1, "most"_L1, "suggestion"_L1, "counted"_L1, "unknown"_L1, "unknownParts"_L1})
                check.remove(key);
            check["weight"_L1] = QString();
            none.append(check);
        }
        m_checks = none;
    }
    m_isCurrent = true;
    if (!before.isEmpty() || !m_checks.isEmpty())
        emit changed();
}
