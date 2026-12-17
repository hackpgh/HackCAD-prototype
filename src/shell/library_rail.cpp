#include "library_rail.h"

#include "project.h"
#include "project_types.h"
#include "screen_part.h"

#include <QList>

LibraryRail::LibraryRail(const Project &project, const ProjectTypes &types, QWidget *parent)
    : QListWidget(parent), m_project(project), m_types(types) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E6"), tr("Library rail"));
}

void LibraryRail::showShelves(const QString &toolSet) {
    QList<ProjectTypes::Named> shelves;
    if (const auto *set = m_types.toolSet(toolSet))
        shelves = set->shelves;
    else if (const auto *type = m_types.type(m_project.usedType(m_types.profiles())))
        shelves = type->shelves;
    clear();
    for (const auto &shelf : shelves) {
        auto *item = new QListWidgetItem(shelf.name, this);
        item->setToolTip(tr("Nothing is on this shelf yet"));
        item->setFlags(Qt::NoItemFlags);
    }
}
