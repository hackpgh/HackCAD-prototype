#include "case_keeping.h"

#include "project.h"
#include "sketch_command.h"

#include <QJsonObject>
#include <QScopedValueRollback>

#include <functional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** An opening on a face that moves with it comes nearer each time; one that never arrives is left after so many. */
constexpr int MOST_IN_A_ROW = 8;

} // namespace

CaseKeeping::CaseKeeping(Project &project, std::function<bool()> mayChange, QObject *parent)
    : QObject(parent), m_project(project), m_mayChange(std::move(mayChange)), m_upkeep(project, u"case_upkeep"_s, [this](const QJsonObject &answer) { keep(answer); }) {
    connect(&project, &Project::bodiesChanged, this, &CaseKeeping::look);
    connect(&project, &Project::rebuilt, this, &CaseKeeping::look);
    connect(&project, &Project::changed, this, [this] {
        if (!m_isSettling)
            m_inARow = 0;
        look();
    });
}

bool CaseKeeping::canLook() const {
    return !m_project.isClosed() && !m_project.redoStep() && !m_project.rebuild().isRunning && !m_project.rebuildWaits() && m_mayChange();
}

void CaseKeeping::look() {
    if (canLook())
        m_upkeep.read({});
    else
        m_upkeep.cancel(); // what changes next looks again
}

// trace: R-ELEC-029.C4
void CaseKeeping::keep(const QJsonObject &answer) {
    if (!canLook() || !answer[u"behind"].toBool() || m_inARow >= MOST_IN_A_ROW)
        return;
    ++m_inARow;
    const QScopedValueRollback settling(m_isSettling, true);
    m_project.execute(commandText(u"settle_case_links"_s, {}, newId()));
}
