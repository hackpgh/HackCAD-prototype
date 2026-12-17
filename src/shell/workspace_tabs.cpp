#include "workspace_tabs.h"

#include "interface_scale.h"
#include "view_modes.h"

#include <QAction>
#include <QFontMetrics>
#include <QHelpEvent>
#include <QKeySequence>
#include <QPainter>
#include <QSignalBlocker>
#include <QStyle>
#include <QStyleOptionFocusRect>
#include <QToolTip>

#include <algorithm>

namespace {

/** The room beside the name on a tab: with large letters little. */
int besideName() { return std::min(scaled(24), 32); }

} // namespace

WorkspaceTabs::WorkspaceTabs(QWidget *parent) : QTabBar(parent) {
    setElideMode(Qt::ElideRight); // which gives each tab a least width with the first letters of its name
}

QSize WorkspaceTabs::tabSizeHint(int index) const {
    auto bold = font();
    bold.setBold(true); // always, so that the tabs stay where they are when another one gets bold
    return {QFontMetrics(bold).horizontalAdvance(tabText(index)) + besideName(), scaled(30)};
}

QSize WorkspaceTabs::minimumSizeHint() const { return sizeHint(); }

int WorkspaceTabs::leastWidth() const {
    int width = 0;
    for (int i = 0; i < count(); ++i)
        if (isTabVisible(i))
            width += minimumTabSizeHint(i).width();
    return width;
}

QString WorkspaceTabs::shownText(int index) const {
    auto bold = font();
    bold.setBold(true);
    return QFontMetrics(bold).elidedText(tabText(index), Qt::ElideRight, tabRect(index).width() - besideName());
}

bool WorkspaceTabs::event(QEvent *event) {
    if (event->type() == QEvent::ToolTip) { // a shortened name, whole beside its keys
        const auto *help = static_cast<QHelpEvent *>(event);
        if (const int tab = tabAt(help->pos()); tab >= 0 && shownText(tab) != tabText(tab)) {
            QToolTip::showText(help->globalPos(), tabText(tab) + QStringLiteral("   ") + tabToolTip(tab), this, tabRect(tab));
            return true;
        }
    }
    return QTabBar::event(event);
}

void WorkspaceTabs::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    for (int i = 0; i < count(); ++i) {
        const auto place = tabRect(i);
        const bool current = i == currentIndex();
        auto letters = font();
        letters.setBold(current);
        painter.setFont(letters);
        painter.setPen(palette().color(QPalette::WindowText));
        painter.drawText(place, Qt::AlignCenter, shownText(i));
        if (current) {
            painter.fillRect(QRect(place.left() + scaled(6), place.bottom() + 1 - scaled(3), place.width() - scaled(12), scaled(3)), palette().highlight());
            if (hasFocus()) {
                QStyleOptionFocusRect focus;
                focus.initFrom(this);
                focus.rect = place.adjusted(scaled(3), scaled(3), -scaled(3), -scaled(5));
                style()->drawPrimitive(QStyle::PE_FrameFocusRect, &focus, &painter, this);
            }
        }
    }
}

WorkspaceSwitch::WorkspaceSwitch(QObject *parent) : QObject(parent), m_tabs(new WorkspaceTabs) {
    for (const auto workspace : {Model, Assembly, Drawing, Cam, Print}) {
        m_tabs->addTab(nameOf(workspace));
        auto *action = new QAction(nameOf(workspace), this);
        action->setObjectName(QStringLiteral("workspace%1").arg(int(workspace) + 1));
        action->setMenuRole(QAction::NoRole);
        action->setCheckable(true);
        action->setShortcut(QKeySequence(Qt::CTRL | Qt::Key(int(Qt::Key_1) + int(workspace))));
        connect(action, &QAction::triggered, this, [this, workspace] { go(workspace); });
        m_actions << action;
        m_tabs->setTabToolTip(workspace, action->shortcut().toString(QKeySequence::NativeText));
    }
    m_tabs->setUsesScrollButtons(false);
    m_tabs->setExpanding(false); // after the tabs, because this is what gives them their places
    connect(m_tabs, &QTabBar::currentChanged, this, [this](int tab) { go(Workspace(tab)); });
}

QString WorkspaceSwitch::nameOf(Workspace workspace) {
    switch (workspace) {
    case Model: return tr("Model");
    case Assembly: return tr("Assembly");
    case Drawing: return tr("Drawing");
    case Cam: return tr("CAM");
    case Print: return tr("Print");
    }
    return {};
}

void WorkspaceSwitch::go(Workspace workspace) {
    if (!m_tabs->isTabVisible(workspace))
        return;
    if (workspace != m_workspace) {
        emit leaving();
        m_viewport->modes().set(ViewMode::Select);
        m_places[m_workspace] = m_viewport->place();
        m_workspace = workspace;
        Viewport::Place fresh;
        fresh.camera.perspective = true;
        m_viewport->setPlace(m_places[workspace].value_or(fresh));
    }
    {
        const QSignalBlocker quiet(m_tabs);
        m_tabs->setCurrentIndex(workspace);
    }
    m_tabs->update();
    for (qsizetype i = 0; i < m_actions.size(); ++i)
        m_actions[i]->setChecked(i == workspace);
    emit shown(workspace);
}

void WorkspaceSwitch::showPrint(bool shown) {
    if (!shown && m_workspace == Print)
        go(Model);
    {
        const QSignalBlocker quiet(m_tabs);
        m_tabs->setTabVisible(Print, shown);
    }
    m_actions[Print]->setVisible(shown); // which also switches its shortcut off
}

void WorkspaceSwitch::start() {
    m_places = {};
    go(Model);
    m_places = {}; // the place in the workspace that was left belongs to the other project
    Viewport::Place fresh;
    fresh.camera.perspective = true;
    m_viewport->setPlace(fresh);
}
