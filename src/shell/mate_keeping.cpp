#include "mate_keeping.h"

#include "assembly_work.h"
#include "project.h"

#include <QJsonArray>

#include <utility>

using Qt::StringLiterals::operator""_s;
using Qt::StringLiterals::operator""_L1;

MateKeeping::MateKeeping(Project &project, AssemblyWork &work, QObject *parent)
    : QObject(parent), m_project(project), m_work(work), m_upkeep(project, u"mate_upkeep"_s, [this](const QJsonObject &answer) { keep(answer); }) {
    connect(&work, &AssemblyWork::listChanged, this, &MateKeeping::look);
    connect(&project, &Project::bodiesChanged, this, &MateKeeping::look);
    connect(&project, &Project::rebuilt, this, &MateKeeping::look);
}

void MateKeeping::setPaused(bool isPaused) {
    if (std::exchange(m_isPaused, isPaused) != isPaused)
        look();
}

void MateKeeping::look() {
    if (m_isPaused || !m_work.isShown() || m_project.isClosed() || m_project.redoStep())
        return m_upkeep.cancel();
    if (m_project.rebuild().isRunning || m_project.rebuildWaits())
        return m_upkeep.cancel(); // reading would work the shapes out at once; bodiesChanged() comes after the rebuild (R-HIST-016 C3)
    m_upkeep.read({}); // refused by the core when a rebuild has just begun
}

void MateKeeping::keep(const QJsonObject &answer) {
    if (!m_work.isShown() || m_project.redoStep())
        return;
    const auto pairs = answer["pairs"_L1].toArray();
    if (answer["behind"_L1].toBool())
        m_work.run(u"settle_mates"_s, {});
    else if (!pairs.isEmpty())
        m_work.run(u"add_automatic_mates"_s, {{"pairs"_L1, pairs}});
}
