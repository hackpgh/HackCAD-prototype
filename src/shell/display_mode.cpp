#include "display_mode.h"

#include "viewport.h"
#include "workspace_tabs.h"

#include <QAction>
#include <QActionGroup>
#include <QMenu>

#include <cstddef>

DisplayMode::DisplayMode(const ModeHost &host)
    : QObject(&host.owner), m_view(host.viewport), m_workspaces(host.workspaces), m_menu(new QMenu(&host.viewport)) {
    m_displays.fill(render::Display::shaded_edges);
    m_menu->setObjectName(QStringLiteral("displayMenu"));
    m_menu->setAccessibleName(tr("How the model is drawn"));
    m_menu->setAttribute(Qt::WA_NoMouseReplay); // a click on the button closes it and does not open it again

    auto *one = new QActionGroup(this);
    const auto add = [&](render::Display display, const char *name) {
        auto *action = new QAction(ViewRow::nameOf(display), this);
        action->setObjectName(QLatin1StringView(name));
        action->setCheckable(true);
        one->addAction(action);
        connect(action, &QAction::triggered, this, [this, display] { use(display); });
        m_actions.at(std::size_t(display)) = action;
    };
    add(render::Display::shaded, "displayShaded");
    add(render::Display::shaded_edges, "displayShadedEdges");
    add(render::Display::wireframe, "displayWireframe");
    add(render::Display::xray, "displayXray");
    m_menu->addActions(one->actions());

    auto *inMenuBar = new QMenu(tr("Display"), &host.viewport); // its own, as macOS shows a menu of the menu bar in no other place
    inMenuBar->setObjectName(QStringLiteral("viewDisplay"));
    inMenuBar->addActions(one->actions());
    m_view.addViewAction(inMenuBar->menuAction());

    auto &button = m_view.corner().row().display();
    connect(&button, &QAbstractButton::clicked, this, &DisplayMode::open);
    connect(m_menu, &QMenu::aboutToHide, &button, [&button] { button.setDown(false); });
    connect(&m_workspaces, &WorkspaceSwitch::shown, this, &DisplayMode::show);
    show();
    join(host.modes);
}

void DisplayMode::open() {
    auto &button = m_view.corner().row().display();
    button.setDown(true);
    // The place comes from the view: over a view with a window of its own, that of the corner is not seen.
    m_menu->popup(m_view.mapToGlobal(button.mapTo(&m_view, QPoint(0, button.height()))));
    m_menu->setActiveAction(&actionOf(m_view.display())); // for the arrow keys
}

void DisplayMode::use(render::Display display) {
    m_displays.at(std::size_t(m_workspaces.workspace())) = display;
    show();
}

void DisplayMode::projectStarted() {
    m_displays.fill(render::Display::shaded_edges);
    show();
}

/** Draws the bodies as in the workspace that is shown, and says so. */
void DisplayMode::show() {
    const auto display = m_displays.at(std::size_t(m_workspaces.workspace()));
    m_view.setDisplay(display);
    m_view.corner().row().showDisplay(display);
    actionOf(display).setChecked(true);
}
