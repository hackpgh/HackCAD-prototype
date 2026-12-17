#include "type_chip.h"

#include "interface_scale.h"
#include "project.h"
#include "project_types.h"
#include "screen_part.h"
#include "settings.h"
#include "type_dialog.h"

#include <QAction>
#include <QMenu>

TypeChip::TypeChip(Project &project, const ProjectTypes &types, Settings &settings, QWidget *parent)
    : QToolButton(parent), m_project(project), m_types(types), m_choices(settings) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E2"), tr("Project type"));
    setAutoRaise(true);
    setPopupMode(QToolButton::InstantPopup);
    whenScaled(*this, [this] {
        setStyleSheet(QStringLiteral("QToolButton::menu-indicator { image: none; }")); // again, as it keeps the letters it was set with
        setMinimumHeight(scaled(26));
    });
    setFocusPolicy(Qt::TabFocus);
    m_menu = new QMenu(this);
    m_menu->setToolTipsVisible(true);
    setMenu(m_menu);
    // Made before the window hears of the change, so that it shows the type with the menu built anew.
    connect(&types, &ProjectTypes::changed, this, [this] { m_menu->clear(); }); // a type may have another name now
}

void TypeChip::showType() {
    const auto used = m_project.usedType(m_types.profiles());
    setText(tr("%1 ▾").arg(m_types.nameOf(used)));
    setAccessibleDescription(m_types.nameOf(used));
    if (m_menu->isEmpty()) {
        for (const auto &type : m_types.types()) {
            auto *action = m_menu->addAction(type.name);
            action->setCheckable(true);
            action->setData(type.id);
            action->setToolTip(type.summary);
            connect(action, &QAction::triggered, this, [this, id = type.id] {
                changeType(m_project, m_types, id, m_project.toolSets());
                showType(); // as the menu has marked what was clicked, also when nothing has changed
            });
        }
        m_menu->addSeparator();
        m_allTools = m_menu->addAction(tr("Show all tools"));
        m_allTools->setObjectName(QStringLiteral("showAllTools"));
        m_allTools->setCheckable(true);
        m_allTools->setToolTip(tr("The toolbar shows the tools of every project type, until you turn this off"));
        connect(m_allTools, &QAction::triggered, &m_choices, &Settings::setShowsAllTools);
        auto *sets = m_menu->addAction(tr("Tool sets…"), this, &TypeChip::toolSetsWanted);
        sets->setObjectName(QStringLiteral("typeToolSets"));
        sets->setToolTip(tr("Add the tools of another craft to this project"));
    }
    for (auto *action : m_menu->actions())
        if (action->data().isValid())
            action->setChecked(action->data().toString() == used);
    m_allTools->setChecked(m_choices.showsAllTools());
}
