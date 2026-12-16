#include "workspace_frame.h"

#include "command_search.h"
#include "interface_scale.h"
#include "mark_toggle.h"
#include "model_tree.h"
#include "parameters_panel.h"
#include "rule_list.h"
#include "screen_part.h"
#include "short_label.h"
#include "side_panel.h"
#include "sketch_bar.h"
#include "sketch_mode.h"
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
    m_sketchBar = new SketchBar;
    layout->addWidget(m_sketchBar);
    m_search = new CommandSearch(project, types, settings, tools, this);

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
    m_lostFace = new LostFaceBanner;
    middle->addWidget(m_lostFace);
    middle->addWidget(m_viewport, 1);
    auto *hint = new QWidget;
    nameScreenPart(*hint, QLatin1StringView("SCR-SHELL-02.E10"), tr("Hint bar"));
    auto *hintRow = new QHBoxLayout(hint);
    setScaledMargins(*hintRow, 6);
    m_hint = new ShortLabel(ShortLabel::Takes);
    m_hint->setObjectName(QStringLiteral("hint"));
    hintRow->addWidget(m_hint, 1);
    m_marks = new MarkToggle(settings);
    hintRow->addWidget(m_marks);
    middle->addWidget(hint);
    m_area->addPart(PanelArea::Right, tr("Properties"), QStringLiteral("properties"), makeProperties(), 1);

    m_timeline = new Timeline(project, selection);
    layout->addWidget(m_timeline);
    m_sketch = new SketchMode(project, selection, tools, *m_viewport);
    m_sketch->setParent(this);

    makeParameters();
    makeKeys();
    connectSketch();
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
    showProject();
    start();
    whenScaled(*this, [this] {
        if (testAttribute(Qt::WA_Resized)) // a hidden window hears nothing else
            m_area->setNarrow(width() < scaled(NARROW));
    });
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
            m_sketch->escape();
    });
}

/** Makes the panel with the parameters, which is open for as long as its tool is on. */
void WorkspaceFrame::makeParameters() {
    const auto id = QStringLiteral("parameters");
    m_parameters = new ParametersPanel(m_project, m_selection, *m_viewport, m_viewport->drawsIntoWindow());
    if (!m_tools.action(id))
        m_tools.add(id, tr("Parameters"), ToolRegister::Nothing | ToolRegister::Face | ToolRegister::Edge | ToolRegister::Vertex | ToolRegister::Body);
    m_tools.build(id, [this] { m_parameters->open(); }, [this] { m_parameters->close(); }, m_parameters);
    connect(m_parameters, &ParametersPanel::doneWanted, &m_tools, &ToolRegister::endActive);
}

/** Lets the bars, the tree and the timeline work with the open sketch. */
void WorkspaceFrame::connectSketch() {
    const auto open = [this](const QString &sketch) {
        setWorkspace(Model);
        m_sketch->open(sketch);
    };
    connect(m_sketch, &SketchMode::changed, this, &WorkspaceFrame::showSketch);
    connect(m_sketchBar, &SketchBar::finishWanted, m_sketch, &SketchMode::finish);
    connect(m_sketchBar, &SketchBar::toolWanted, m_sketch, &SketchMode::useTool);
    connect(m_sketchBar, &SketchBar::constructionWanted, m_sketch, &SketchMode::switchConstruction);
    m_rules = new RuleList(m_sketch->rules(), m_settings->parentWidget());
    static_cast<QVBoxLayout *>(m_settings->parentWidget()->layout())->insertWidget(2, m_rules, 1);
    auto &constrain = m_sketch->constrain();
    connect(m_rules, &RuleList::fittingWanted, &constrain, &SketchConstrain::pickAt);
    connect(m_sketchBar, &SketchBar::ruleWanted, m_sketch, &SketchMode::useRule);
    connect(m_sketchBar, &SketchBar::menuOpens, this, [this] { m_sketchBar->showFitting(m_sketch->constrain().fits().rules); });
    m_search->setMore([this] { return m_sketchBar->searchEntries(m_sketch->sketch().has_value()); });
    connect(m_search, &CommandSearch::moreWanted, m_sketchBar, &SketchBar::use);
    const auto filter = [this] { m_sketch->marks().setFilter(m_choices.markFilter()); };
    connect(&m_choices, &Settings::markFilterChanged, this, filter);
    filter();
    connect(m_lostFace, &LostFaceBanner::pickWanted, m_sketch, &SketchMode::pickFace);
    connect(m_tree, &ModelTree::openWanted, this, open);
    connect(m_tree, &ModelTree::partChosen, m_sketch, &SketchMode::setPart);
    connect(m_timeline, &Timeline::openWanted, this, open);
    connect(m_timeline, &Timeline::partChosen, m_sketch, &SketchMode::setPart);
    showSketch();
}

/** Shows the controls of the open sketch, or those of the model. */
void WorkspaceFrame::showSketch() {
    const auto &sketch = m_sketch->sketch();
    auto *bar = sketch ? static_cast<QWidget *>(m_sketchBar) : m_toolBar;
    auto *other = sketch ? static_cast<QWidget *>(m_toolBar) : m_sketchBar;
    other->hide(); // first, as there is room for one
    bar->show();
    m_sketchBar->showTool(m_sketch->tool(), !m_sketch->picks().selected().isEmpty());
    m_viewport->setProjectionKey(!sketch); // in a sketch O is the tool Offset (SCR-SHELL-06.I4)
    m_lostFace->setVisible(sketch && sketch->lostFace);
    m_marks->setVisible(sketch.has_value());
    m_rules->setVisible(sketch.has_value());
    QStringList shapes;
    for (const auto &item : m_sketch->picks().items())
        if (!shapes.contains(item.entity))
            shapes << item.entity;
    m_rules->setSelection(shapes);
    m_tree->showOpen(sketch ? sketch->id : QString());
    m_timeline->showOpen(sketch ? sketch->id : QString());
    showSelection();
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
    auto *bar = m_sketch->sketch() ? static_cast<QWidget *>(m_sketchBar) : m_toolBar;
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
        if (m_parameters->isVisible()) // it lies over the view
            into(m_parameters);
        else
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
    m_sketch->leave();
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
        m_sketch->finish();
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

/** Writes what the hint bar and the properties say about the active tool or the selection. */
void WorkspaceFrame::showSelection() {
    const auto &items = m_selection.items();
    const auto *tool = m_tools.action(m_tools.active());
    const auto mode = m_viewport->modes().mode();
    const auto &sketch = m_sketch->sketch();
    m_escape->setEnabled(mode != ViewMode::Select || tool || sketch || m_area->isPanelOpen()); // otherwise the viewport takes Esc
    const auto needed = m_tools.needs(m_tools.active());
    QString hint;
    if (tool)
        hint = needed.isEmpty() ? tr("%1 is on · Esc ends it").arg(tool->iconText())
                                : tr("%1 · Esc ends %2").arg(needed, tool->iconText());
    else if (!m_project.features().isEmpty())
        hint = items.empty() ? tr("Click a face, an edge or a corner to select it") : tr("Shift-click selects more · Esc selects nothing");
    if (sketch || m_sketch->isPicking())
        hint = m_sketch->hint();
    if (!m_choices.isGuided() && !m_sketch->hintIsNeeded())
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
    if (sketch)
        names = {sketch->name};
    m_what->setText(tool ? tool->iconText() : names.join(QStringLiteral(", ")));
    m_what->setVisible(!m_what->text().isEmpty());
    m_settings->setText(m_what->text().isEmpty() ? tr("Select something to see its settings") : tr("No settings to change here yet"));
    if (sketch)
        m_settings->setText(m_sketch->whereItLies());
}

void WorkspaceFrame::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    m_area->setNarrow(event->size().width() < scaled(NARROW));
}
