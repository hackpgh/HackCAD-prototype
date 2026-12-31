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
#include <utility>

namespace {

/** The room beside the name on a tab: with large letters little. */
int besideName() { return std::min(scaled(24), 32); }
/** The room beside a shortened name, less again: with the widest letters every tab then still fits (#189). */
int besideShortName() { return std::min(scaled(8), 16); }

/** The letters of the tabs, which are always as wide as bold ones. */
QFontMetrics metricsOf(const QWidget &tabs) {
    auto bold = tabs.font();
    bold.setBold(true);
    return QFontMetrics(bold);
}

/**
 * The name shortened with "…" to the most letters that fit in `room`, and at least to its first letter. Measured with
 * horizontalAdvance(), rounded, as the size of the tabs is: QFontMetrics::elidedText() does not round, and so shortened a name on a
 * tab as wide as it asked for where the name's width rounds down, as "CAM" and "Print" did with the fonts of GitHub's machines.
 */
QString shortened(const QFontMetrics &metrics, const QString &name, int room) {
    QString result;
    for (qsizetype letters = 1; letters < name.size(); ++letters) {
        if (name.at(letters - 1).isHighSurrogate())
            continue; // never half a letter
        auto candidate = name.left(letters) + QChar(0x2026);
        if (!result.isEmpty() && metrics.horizontalAdvance(candidate) > room)
            break;
        result = std::move(candidate);
    }
    return result.isEmpty() ? name : result;
}

} // namespace

WorkspaceTabs::WorkspaceTabs(QWidget *parent) : QTabBar(parent) {
    setElideMode(Qt::ElideRight); // which lets a tab be narrower than its name, down to minimumTabSizeHint()
}

QSize WorkspaceTabs::tabSizeHint(int index) const {
    // bold always, so that the tabs stay where they are when another one gets bold
    return {metricsOf(*this).horizontalAdvance(tabText(index)) + besideName(), scaled(30)};
}

QSize WorkspaceTabs::minimumTabSizeHint(int index) const {
    // Its first letter and "…", and not Qt's two letters and "...": with the widest letters all five tabs then still fit (#189).
    const auto metrics = metricsOf(*this);
    const auto name = tabText(index);
    const int whole = metrics.horizontalAdvance(name) + besideName();
    const int least = metrics.horizontalAdvance(shortened(metrics, name, 0)) + besideShortName();
    return {std::max(std::min(whole, least), 24), scaled(30)};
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
    const auto metrics = metricsOf(*this);
    const auto name = tabText(index);
    const int width = tabRect(index).width();
    if (metrics.horizontalAdvance(name) + besideName() <= width) // as tabSizeHint() measures it
        return name;
    return shortened(metrics, name, width - besideShortName());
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
    m_tabs->updateGeometry(); // which Qt leaves out: in a window that is already open the tab had no room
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
