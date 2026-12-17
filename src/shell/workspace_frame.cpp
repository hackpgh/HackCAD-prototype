#include "workspace_frame.h"

#include "command_search.h"
#include "interface_scale.h"
#include "model_tree.h"
#include "screen_part.h"
#include "short_label.h"
#include "side_panel.h"
#include "tool_bar.h"
#include "type_dialog.h"

#include <QAction>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QStyleOptionFocusRect>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <iterator>
#include <optional>

namespace {

constexpr int NARROW = 1440; ///< A window less wide, at 100 %, has rails instead of side panels.

/** A label whose text may be cut, so that it never makes the window wider. */
QLabel *smallLabel(const char *name) {
    auto *label = new QLabel;
    label->setObjectName(QLatin1StringView(name));
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    return label;
}

} // namespace

QSize WorkspaceTabs::tabSizeHint(int index) const {
    auto bold = font();
    bold.setBold(true); // always, so that the tabs stay where they are when another one gets bold
    return {QFontMetrics(bold).horizontalAdvance(tabText(index)) + std::min(scaled(24), 32), scaled(30)}; // with large letters little around them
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
        painter.drawText(place, Qt::AlignCenter, tabText(i));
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

WorkspaceFrame::WorkspaceFrame(Project &project, Settings &settings, const ProjectTypes &types, Selection &selection, ToolRegister &tools,
                               QWidget *parent)
    : QWidget(parent), m_project(project), m_choices(settings), m_types(types), m_selection(selection), m_tools(tools) {
    setObjectName(QStringLiteral("workspace"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(makeTop());
    m_toolBar = new ToolBar(project, types, tools);
    m_toolBar->setShrunk(settings.shrunkGroups());
    m_toolBar->setAll(settings.showsAllTools());
    layout->addWidget(m_toolBar);
    m_search = new CommandSearch(project, types, settings, tools, this);
    m_search->setMore([this] {
        QList<SearchEntry> entries;
        for (const auto *mode : m_modes.all())
            entries << mode->searchEntries();
        return entries;
    });
    connect(m_search, &CommandSearch::moreWanted, this, [this](const QString &id) {
        for (auto *mode : m_modes.all())
            if (mode->useEntry(id))
                return;
    });

    m_area = new PanelArea(settings, this);
    layout->addWidget(m_area, 1);
    auto *middle = new QVBoxLayout(m_area->centre());
    middle->setContentsMargins(0, 0, 0, 0);
    middle->setSpacing(0);
    m_tree = new ModelTree(project, selection);
    m_area->addPart(PanelArea::Left, tr("Model tree"), QStringLiteral("tree"), m_tree, 3);
    m_library = new QListWidget;
    nameScreenPart(*m_library, QLatin1StringView("SCR-SHELL-02.E6"), tr("Library rail"));
    m_area->addPart(PanelArea::Left, tr("Library"), QStringLiteral("library"), m_library, 1);
    m_viewport = new Viewport(project, selection, m_area->centre()); // at its final place, as its window cannot move to another one
    m_area->centre()->setFocusProxy(m_viewport);
    middle->addWidget(m_viewport, 1);
    auto *hint = new QWidget;
    nameScreenPart(*hint, QLatin1StringView("SCR-SHELL-02.E10"), tr("Hint bar"));
    auto *hintRow = new QHBoxLayout(hint);
    setScaledMargins(*hintRow, 6);
    m_hint = new ShortLabel(ShortLabel::Takes);
    m_hint->setObjectName(QStringLiteral("hint"));
    hintRow->addWidget(m_hint, 1);
    middle->addWidget(hint);
    auto *properties = makeProperties();
    m_area->addPart(PanelArea::Right, tr("Properties"), QStringLiteral("properties"), properties, 1);

    m_timeline = new Timeline(project, selection);
    layout->addWidget(m_timeline);

    makeKeys();
    m_aboveView = middle;
    m_hintRow = hintRow;
    m_propertiesFrame = properties;
    m_propertiesLayout = static_cast<QBoxLayout *>(properties->layout());
    // Beside the toolbar in this very layout: one inside it would keep an old smallest width when the letters or the tools change.
    const auto addBar = [this, layout](QWidget *bar) { layout->insertWidget(layout->indexOf(m_area), bar); };
    buildModes({project, settings, selection, tools, *m_viewport, *m_tree, *m_timeline, m_modes, *this, addBar, *middle, *hintRow,
                *static_cast<QBoxLayout *>(properties->layout()), [this] { setWorkspace(Model); }});
    m_modes.onChange([this] { showModes(); });
    connect(m_toolBar, &ToolBar::setChanged, this, [this] {
        showLibrary();
        emit toolSetChanged();
    });
    connect(&tools, &ToolRegister::activeChanged, this, [this] {
        if (!m_tools.active().isEmpty())
            m_viewport->modes().set(ViewMode::Select); // a tool needs the left button
        showSelection();
    });
    connect(&m_viewport->modes(), &ViewModes::changed, this, &WorkspaceFrame::showSelection);
    connect(m_area, &PanelArea::panelsChanged, this, &WorkspaceFrame::showSelection);
    connect(m_area, &PanelArea::panelsChanged, this, &WorkspaceFrame::arrangeFocus); // panels that change place leave the chain
    connect(&selection, &Selection::changed, this, &WorkspaceFrame::showSelection);
    connect(&tools, &ToolRegister::changed, this, &WorkspaceFrame::showSelection);
    connect(&project, &Project::changed, this, &WorkspaceFrame::showProject);
    connect(&project, &Project::opened, this, &WorkspaceFrame::start);
    connect(&settings, &Settings::guidedChanged, this, &WorkspaceFrame::showSelection);
    connect(&settings, &Settings::allToolsChanged, this, [this] {
        m_toolBar->setAll(m_choices.showsAllTools());
        showType();
    });
    connect(&settings, &Settings::shrunkGroupsChanged, this, [this] { m_toolBar->setShrunk(m_choices.shrunkGroups()); });
    connect(m_toolBar, &ToolBar::shrunkWanted, &settings, &Settings::setShrunkGroups);
    connect(m_search, &CommandSearch::settingWanted, this, &WorkspaceFrame::settingWanted);
    connect(m_search, &CommandSearch::toolWanted, this, [this](const QString &tool) {
        setWorkspace(Model); // where all tools are, so far
        m_viewport->setFocus();
        m_tools.start(tool);
    });
    connect(&types, &ProjectTypes::changed, this, [this] {
        m_typeMenu->clear(); // a type may have another name now
        showProject();
    });
    showBars();
    showProject();
    start();
    arrangeFocus();
    whenScaled(*this, [this] {
        if (testAttribute(Qt::WA_Resized)) // a hidden window hears nothing else
            m_area->setNarrow(width() < scaled(NARROW));
    });
}

WorkspaceFrame::~WorkspaceFrame() {
    m_modes.onChange({}); // nobody looks any more
    const auto modes = m_modes.all();
    for (auto mode = modes.rbegin(); mode != modes.rend(); ++mode)
        if (const auto *object = dynamic_cast<QObject *>(*mode); object && object->parent() == this) // others have another owner
            delete *mode; // which takes itself off the list
}

const QString &WorkspaceFrame::toolSet() const { return m_toolBar->set(); }

/** Makes the line with the tabs, the type and the command search. */
QWidget *WorkspaceFrame::makeTop() {
    auto *top = new QWidget;
    auto *row = new QHBoxLayout(top);
    setScaledMargins(*row, 6, 2, 6, 2);
    setScaledSpacing(*row, 8);
    m_tabs = new WorkspaceTabs;
    nameScreenPart(*m_tabs, QLatin1StringView("SCR-SHELL-02.E1"), tr("Workspace tabs"));
    for (const auto workspace : {Model, Assembly, Drawing, Cam, Print}) {
        m_tabs->addTab(workspaceName(workspace));
        auto *action = new QAction(workspaceName(workspace), this);
        action->setObjectName(QStringLiteral("workspace%1").arg(int(workspace) + 1));
        action->setMenuRole(QAction::NoRole);
        action->setCheckable(true);
        action->setShortcut(QKeySequence(Qt::CTRL | Qt::Key(int(Qt::Key_1) + int(workspace))));
        connect(action, &QAction::triggered, this, [this, workspace] { setWorkspace(workspace); });
        m_actions << action;
        m_tabs->setTabToolTip(workspace, action->shortcut().toString(QKeySequence::NativeText));
    }
    m_tabs->setUsesScrollButtons(false);
    m_tabs->setExpanding(false); // after the tabs, because this is what gives them their places
    connect(m_tabs, &QTabBar::currentChanged, this, [this](int tab) { setWorkspace(Workspace(tab)); });
    row->addWidget(m_tabs);

    m_type = new QToolButton;
    nameScreenPart(*m_type, QLatin1StringView("SCR-SHELL-02.E2"), tr("Project type"));
    m_type->setAutoRaise(true);
    m_type->setPopupMode(QToolButton::InstantPopup);
    whenScaled(*m_type, [this] {
        m_type->setStyleSheet(QStringLiteral("QToolButton::menu-indicator { image: none; }")); // again, as it keeps the letters it was set with
        m_type->setMinimumHeight(scaled(26));
    });
    m_type->setFocusPolicy(Qt::TabFocus);
    m_typeMenu = new QMenu(m_type);
    m_typeMenu->setToolTipsVisible(true);
    m_type->setMenu(m_typeMenu);
    row->addWidget(m_type);
    row->addStretch(1);

    m_searchField = new SearchField;
    nameScreenPart(*m_searchField, QLatin1StringView("SCR-SHELL-02.E3"), tr("Command search"));
    m_searchField->setWords(tr("Search tools, parts, settings, help"), QKeySequence(Qt::CTRL | Qt::Key_K).toString(QKeySequence::NativeText),
                            tr("Search"));
    setScaledMaximumWidth(*m_searchField, 330);
    whenScaled(*m_searchField, [this] { m_searchField->setMinimumWidth(std::min(scaled(120), 160)); }); // "Search" in large letters
    connect(m_searchField, &SearchField::searchWanted, this, &WorkspaceFrame::searchFor);
    row->addWidget(m_searchField, 4);
    row->addStretch(1);
    return top;
}

QWidget *WorkspaceFrame::makeProperties() {
    auto *properties = new QFrame;
    nameScreenPart(*properties, QLatin1StringView("SCR-SHELL-02.E9"), tr("Properties panel"));
    properties->setFrameShape(QFrame::StyledPanel);
    properties->setFocusPolicy(Qt::TabFocus); // a region that F6 reaches, though it has no fields yet
    auto *layout = new QVBoxLayout(properties);
    setScaledMargins(*layout, 8);
    setScaledSpacing(*layout, 6);
    m_what = smallLabel("propertiesOf");
    auto bold = m_what->font();
    bold.setBold(true);
    m_what->setFont(bold);
    m_settings = smallLabel("propertiesText");
    m_settings->setForegroundRole(QPalette::PlaceholderText);
    layout->addWidget(m_what);
    layout->addWidget(m_settings);
    layout->addStretch(); // the rules of a sketch go above it
    return properties;
}

void WorkspaceFrame::makeKeys() {
    const auto key = [this](const char *name, const QKeySequence &shortcut, auto &&triggered) {
        auto *action = new QAction(this);
        action->setObjectName(QLatin1StringView(name));
        action->setShortcut(shortcut);
        connect(action, &QAction::triggered, this, triggered);
        m_keys << action;
        return action;
    };
    key("nextRegion", Qt::Key_F6, [this] { moveFocus(1); });
    key("previousRegion", Qt::SHIFT | Qt::Key_F6, [this] { moveFocus(-1); });
    key("commandSearch", Qt::CTRL | Qt::Key_K, [this] { searchFor(); });
    m_escape = key("endTool", Qt::Key_Escape, [this] {
        if (m_viewport->modes().isOn())
            m_viewport->modes().set(ViewMode::Select); // first, as this is what the hint bar says
        else if (m_area->isPanelOpen())
            m_area->closePanels();
        else
            for (auto *mode : m_modes.all())
                if (mode->wantsEscape())
                    return mode->escape();
    });
}

/** Shows the bar of the mode that is open, or the toolbar, and what the modes say. */
void WorkspaceFrame::showModes() {
    arrangeFocus();
    showBars();
    showSelection();
    emit modesChanged();
}

/**
 * Sets the order of Tab (R-APP-025.C2): the toolbar or the bar of a mode, the tree, what lies above the view, the view, what a mode
 * put after the hint, the properties and what a mode put into them, what lies over the view, the timeline. A mode builds into the
 * layouts it is given and needs to do nothing for its place. Inside a region the order stays as it is, so what a region sets itself
 * (the rows of the rule list, the buttons of the toolbar) holds.
 */
void WorkspaceFrame::arrangeFocus() {
    if (!m_propertiesFrame)
        return;
    const auto widgetsOf = [](const QBoxLayout *layout, const QWidget *except = nullptr) {
        QList<QWidget *> found;
        for (int i = 0; layout && i < layout->count(); ++i)
            if (auto *widget = layout->itemAt(i)->widget(); widget && widget != except)
                found << widget;
        return found;
    };
    QList<QWidget *> roots; // in the order of Tab; the deepest root that holds a widget is its region
    roots << m_toolBar;
    for (const auto *mode : m_modes.all())
        if (auto *bar = mode->bar())
            roots << bar;
    roots << m_tree << widgetsOf(m_aboveView, m_viewport);
    roots << m_viewport;
    for (auto *widget : widgetsOf(m_hintRow))
        roots << widget;
    roots << m_propertiesFrame;
    for (auto *widget : widgetsOf(m_propertiesLayout))
        if (!qobject_cast<QLabel *>(widget))
            roots << widget;
    for (const auto *mode : m_modes.all())
        if (auto *over = mode->overView())
            roots << over;
    roots << m_timeline;
    const auto depth = [](const QWidget *widget) {
        int levels = 0;
        for (; widget; widget = widget->parentWidget())
            ++levels;
        return levels;
    };
    QList<QList<QWidget *>> regions(roots.size());
    for (auto *at = nextInFocusChain(); at && at != this; at = at->nextInFocusChain()) {
        qsizetype best = -1;
        for (qsizetype i = 0; i < roots.size(); ++i)
            if (roots[i]->isAncestorOf(at) || roots[i] == at)
                if (best < 0 || depth(roots[i]) >= depth(roots[best]))
                    best = i;
        if (best >= 0 && at->focusPolicy() != Qt::NoFocus) // setTabOrder() ignores the others
            regions[best] << at;
    }
    QWidget *before = nullptr;
    for (const auto &region : regions)
        for (auto *widget : region) {
            if (before)
                setTabOrder(before, widget);
            before = widget;
        }
}

/** The bar that is shown: that of the first open mode, or the toolbar. */
QWidget *WorkspaceFrame::shownBar() const {
    for (const auto *mode : m_modes.all())
        if (mode->isOpen() && mode->bar())
            return mode->bar();
    return m_toolBar;
}

void WorkspaceFrame::showBars() {
    auto *shown = shownBar();
    for (const auto *mode : m_modes.all())
        if (mode->bar() && mode->bar() != shown)
            mode->bar()->hide(); // first, as there is room for one
    if (shown != m_toolBar)
        m_toolBar->hide();
    shown->show();
}

/** Puts the focus into the next region, or the one before. */
void WorkspaceFrame::moveFocus(int by) {
    const auto inside = [](const QWidget *region) {
        const auto *focused = region->window()->focusWidget();
        return focused && (focused == region || region->isAncestorOf(focused));
    };
    const auto sideHasFocus = [&](PanelArea::Side side) {
        const auto *rail = m_area->findChild<QWidget *>(side == PanelArea::Left ? QStringLiteral("leftRail") : QStringLiteral("rightRail"));
        return inside(m_area->panel(side)) || inside(rail);
    };
    const int count = 5;
    auto *bar = shownBar();
    const bool has[count] = {inside(bar), sideHasFocus(PanelArea::Left), inside(m_viewport), sideHasFocus(PanelArea::Right),
                             inside(m_timeline)};
    const int now = int(std::find(std::begin(has), std::end(has), true) - std::begin(has));
    const auto into = [](QWidget *region) {
        for (auto *widget : region->findChildren<QWidget *>())
            if (widget->isVisibleTo(region) && widget->isEnabled() && (widget->focusPolicy() & Qt::TabFocus))
                return widget->setFocus(Qt::TabFocusReason);
        region->setFocus(Qt::TabFocusReason); // nothing in it can take the focus now
    };
    switch (now == count ? (by > 0 ? 0 : count - 1) : (now + by + count) % count) {
    case 0: into(bar); break;
    case 1: m_area->focusSide(PanelArea::Left); break;
    case 2:
        for (const auto *mode : m_modes.all())
            if (auto *over = mode->overView(); over && over->isVisible()) // it lies over the view
                return into(over);
        m_viewport->setFocus(Qt::TabFocusReason);
        break;
    case 3: m_area->focusSide(PanelArea::Right); break;
    default: into(m_timeline); break;
    }
}

QString WorkspaceFrame::workspaceName(Workspace workspace) const {
    switch (workspace) {
    case Model: return tr("Model");
    case Assembly: return tr("Assembly");
    case Drawing: return tr("Drawing");
    case Cam: return tr("CAM");
    case Print: return tr("Print");
    }
    return {};
}

/** Begins a project: in the Model workspace, and framed anew. */
void WorkspaceFrame::start() {
    for (auto *mode : m_modes.all())
        mode->projectStarted();
    m_viewport->modes().set(ViewMode::Select);
    m_places = {};
    setWorkspace(Model);
    m_places = {}; // the place in the workspace that was left belongs to the other project
    Viewport::Place fresh;
    fresh.camera.perspective = true;
    m_viewport->setPlace(fresh);
    m_area->closePanels();
    showSelection();
}

void WorkspaceFrame::setWorkspace(Workspace workspace) {
    if (!m_tabs->isTabVisible(workspace))
        return;
    if (workspace != m_workspace) {
        for (auto *mode : m_modes.all())
            mode->workspaceLeft();
        m_tools.endActive();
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
    m_toolBar->setWorkspace(workspaceName(workspace), workspace == Model);
    showSelection();
    emit workspaceChanged();
}

/** Shows the type, the workspaces it has, and its library. */
void WorkspaceFrame::showProject() {
    showType();
    const bool print = m_project.usedType(m_types.profiles()) == QLatin1String("print3d");
    if (!print && m_workspace == Print)
        setWorkspace(Model);
    {
        const QSignalBlocker quiet(m_tabs);
        m_tabs->setTabVisible(Print, print);
    }
    m_actions[Print]->setVisible(print); // which also switches its shortcut off
    showLibrary();
    showSelection();
}

/** Shows what the project is, in a menu in which another type can be chosen. */
void WorkspaceFrame::showType() {
    const auto used = m_project.usedType(m_types.profiles());
    m_type->setText(tr("%1 ▾").arg(m_types.nameOf(used)));
    m_type->setAccessibleDescription(m_types.nameOf(used));
    if (m_typeMenu->isEmpty()) {
        for (const auto &type : m_types.types()) {
            auto *action = m_typeMenu->addAction(type.name);
            action->setCheckable(true);
            action->setData(type.id);
            action->setToolTip(type.summary);
            connect(action, &QAction::triggered, this, [this, id = type.id] {
                changeType(m_project, m_types, id, m_project.toolSets());
                showType(); // as the menu has marked what was clicked, also when nothing has changed
            });
        }
        m_typeMenu->addSeparator();
        m_allTools = m_typeMenu->addAction(tr("Show all tools"));
        m_allTools->setObjectName(QStringLiteral("showAllTools"));
        m_allTools->setCheckable(true);
        m_allTools->setToolTip(tr("The toolbar shows the tools of every project type, until you turn this off"));
        connect(m_allTools, &QAction::triggered, &m_choices, &Settings::setShowsAllTools);
        auto *sets = m_typeMenu->addAction(tr("Tool sets…"), this, &WorkspaceFrame::changeTypeAndSets);
        sets->setObjectName(QStringLiteral("typeToolSets"));
        sets->setToolTip(tr("Add the tools of another craft to this project"));
    }
    for (auto *action : m_typeMenu->actions())
        if (action->data().isValid())
            action->setChecked(action->data().toString() == used);
    m_allTools->setChecked(m_choices.showsAllTools());
}

void WorkspaceFrame::changeTypeAndSets() { TypeDialog(m_project, m_types, this).exec(); }

void WorkspaceFrame::searchFor(const QString &text) {
    if (isVisible()) // the key also works on the start screen
        m_search->openOver(*m_searchField, m_workspace == Model ? QString() : workspaceName(Model), text);
}

/** Lists the shelves of the type, or of the chosen tool set. */
void WorkspaceFrame::showLibrary() {
    QList<ProjectTypes::Named> shelves;
    if (const auto *set = m_types.toolSet(m_toolBar->set()))
        shelves = set->shelves;
    else if (const auto *type = m_types.type(m_project.usedType(m_types.profiles())))
        shelves = type->shelves;
    m_library->clear();
    for (const auto &shelf : shelves) {
        auto *item = new QListWidgetItem(shelf.name, m_library);
        item->setToolTip(tr("Nothing is on this shelf yet"));
        item->setFlags(Qt::NoItemFlags);
    }
}

/** Writes what the hint bar and the properties say about the active tool or the selection, or what a mode says instead. */
void WorkspaceFrame::showSelection() {
    const auto &items = m_selection.items();
    const auto *tool = m_tools.action(m_tools.active());
    const auto mode = m_viewport->modes().mode();
    std::optional<QString> said, named, described; // the first mode that has a say wins
    bool needed = false, escapes = false;
    for (const auto *each : m_modes.all()) {
        needed = needed || each->hintIsNeeded();
        escapes = escapes || each->wantsEscape();
        if (!said)
            said = each->hint();
        if (!named)
            named = each->name();
        if (!described)
            described = each->properties();
    }
    m_escape->setEnabled(mode != ViewMode::Select || tool || escapes || m_area->isPanelOpen()); // otherwise the viewport takes Esc
    const auto needs = m_tools.needs(m_tools.active());
    QString hint;
    if (tool)
        hint = needs.isEmpty() ? tr("%1 is on · Esc ends it").arg(tool->iconText())
                               : tr("%1 · Esc ends %2").arg(needs, tool->iconText());
    else if (!m_project.features().isEmpty())
        hint = items.empty() ? tr("Click a face, an edge or a corner to select it") : tr("Shift-click selects more · Esc selects nothing");
    if (said)
        hint = *said;
    if (!m_choices.isGuided() && !needed)
        hint.clear();
    if (mode != ViewMode::Select) // what is on and how to leave it is said to everybody
        hint = mode == ViewMode::Pan ? tr("Drag to pan · Esc to stop") : tr("Drag to orbit · Esc to stop");
    m_hint->showText(hint);

    QStringList names;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            for (const auto &item : items)
                if (feature.id == QString::fromStdString(item.body) && !names.contains(feature.name))
                    names << feature.name;
    if (named)
        names = {*named};
    m_what->setText(tool ? tool->iconText() : names.join(QStringLiteral(", ")));
    m_what->setVisible(!m_what->text().isEmpty());
    m_settings->setText(m_what->text().isEmpty() ? tr("Select something to see its settings") : tr("No settings to change here yet"));
    if (described)
        m_settings->setText(*described);
}

void WorkspaceFrame::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    m_area->setNarrow(event->size().width() < scaled(NARROW));
}
