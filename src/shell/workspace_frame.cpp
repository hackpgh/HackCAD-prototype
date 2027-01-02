#include "workspace_frame.h"

#include "assembly_mode.h"
#include "command_search.h"
#include "cutout_mode.h"
#include "cutout_panel.h"
#include "guided_help.h"
#include "interface_scale.h"
#include "library_insert.h"
#include "library_rail.h"
#include "measure_display_dialog.h"
#include "measure_plate_dialog.h"
#include "publish_dialog.h"
#include "model_tree.h"
#include "timeline.h"
#include "screen_part.h"
#include "short_label.h"
#include "side_panel.h"
#include "picture_offer.h"
#include "print_prep.h"
#include "tool_bar.h"
#include "top_row.h"
#include "type_chip.h"
#include "type_dialog.h"
#include "translations.h"

#include <QAction>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QVariant>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <iterator>
#include <optional>
#include <utility>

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

WorkspaceFrame::WorkspaceFrame(Project &project, Settings &settings, const ProjectTypes &types, Selection &selection, ToolRegister &tools,
                               QWidget *parent)
    : QWidget(parent), m_project(project), m_choices(settings), m_types(types), m_tools(tools) {
    setObjectName(QStringLiteral("workspace"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(makeTop());
    m_toolBar = new ToolBar(project, types, tools);
    m_toolBar->setShrunk(settings.shrunkGroups());
    m_toolBar->setAll(settings.showsAllTools());
    layout->addWidget(m_toolBar);
    m_toolBar->setPictures(settings.showsPictures());
    layout->addWidget(new PictureOffer(settings, *m_toolBar, this));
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
    m_area->addPart(PanelArea::Left, tr("Model tree"), QStringLiteral("tree"), m_tree, 1);
    m_library = new LibraryRail(project, types, settings);
    m_area->addPart(PanelArea::Left, tr("Library"), QStringLiteral("library"), m_library, 1); // the search, the shelves and the parts
    connect(m_library, &LibraryRail::importWanted, this, [this] {
        for (auto *mode : m_modes.all())
            if (mode->useEntry(QStringLiteral("import")))
                return;
    });
    connect(m_library, &LibraryRail::publishWanted, this, &WorkspaceFrame::publishTemplate);
    connect(m_library, &LibraryRail::measureWanted, this, &WorkspaceFrame::measurePlate);
    connect(m_library, &LibraryRail::measureDisplayWanted, this, &WorkspaceFrame::measureDisplay);
    connect(m_library, &LibraryRail::projectWanted, this, &WorkspaceFrame::projectWanted);
    auto *inserting = new LibraryInsert(project, *m_library, *m_tree, this); // Insert on the details, and the modes in the tree (SCR-LIB-02)
    inserting->setPlacing([this](const QJsonObject &part) {
        auto *assembly = m_modes.find<AssemblyMode>();
        return assembly && assembly->isOpen() ? std::optional(assembly->place(part)) : std::nullopt;
    });
    m_viewport = new Viewport(project, selection, m_area->centre()); // at its final place, as its window cannot move to another one
    m_switch->keepPlacesOf(*m_viewport);
    m_area->centre()->setFocusProxy(m_viewport);
    middle->addWidget(m_viewport, 1);
    auto *hint = new QWidget;
    nameScreenPart(*hint, QLatin1StringView("SCR-SHELL-02.E10"), tr("Hint bar"));
    auto *hintRow = new QHBoxLayout(hint);
    setScaledMargins(*hintRow, 6);
    m_hint = new ShortLabel(ShortLabel::Takes);
    m_hint->setObjectName(QStringLiteral("hint"));
    showsWordsFrom(*m_hint, WordsFrom::core);
    hintRow->addWidget(m_hint, 1);
    m_answers = new QWidget;
    m_answers->setObjectName(QStringLiteral("hintChoices"));
    m_answers->setAccessibleName(tr("Choices"));
    auto *answers = new QHBoxLayout(m_answers);
    setScaledMargins(*answers, 0);
    m_answers->hide();
    hintRow->addWidget(m_answers);
    middle->addWidget(hint);
    auto *properties = makeProperties();
    m_area->addPart(PanelArea::Right, tr("Properties"), QStringLiteral("properties"), properties, 1);

    m_timeline = new Timeline(project, selection);
    layout->addWidget(m_timeline);
    connect(m_tree, &ModelTree::partChosen, m_timeline, &Timeline::showPart); // the timeline shows the part chosen in the tree
    connect(m_tree, &ModelTree::editWanted, m_timeline, &Timeline::edit);     // Edit and Delete in a row's menu do what those of the
    connect(m_tree, &ModelTree::removeWanted, m_timeline, &Timeline::remove); // history bar do (R-APP-028 C10)

    makeKeys();
    m_aboveView = middle;
    m_hintRow = hintRow;
    m_propertiesFrame = properties;
    m_propertiesLayout = static_cast<QBoxLayout *>(properties->layout());
    m_guide = new GuidedHelp(project, settings, tools, m_modes, *properties, *m_propertiesLayout, m_propertiesLayout->count() - 1,
                             [this] { showSelection(); }, this);
    // Beside the toolbar in this very layout: one inside it would keep an old smallest width when the letters or the tools change.
    const auto addBar = [this, layout](QWidget *bar) { layout->insertWidget(layout->indexOf(m_area), bar); };
    buildModes({project, settings, selection, tools, *m_viewport, *m_tree, *m_timeline, m_modes, *this, addBar, *middle, *hintRow,
                *static_cast<QBoxLayout *>(properties->layout()), [this] { setWorkspace(Model); },
                [this](bool open) {
                    if (!m_area->isNarrow() || m_area->isPanelOpen(PanelArea::Right) == open)
                        return false;
                    m_area->openPanel(PanelArea::Right, open);
                    return true;
                },
                [this](std::function<void()> then) { connect(m_area, &PanelArea::narrowChanged, this, [then = std::move(then)] { then(); }); },
                m_types, *m_switch, *m_library});
    m_modes.onChange([this] { showModes(); });
    connect(&m_modes.find<CutoutMode>()->panel(), &CutoutPanel::measureWanted, this, &WorkspaceFrame::measureDisplay);
    connect(m_toolBar, &ToolBar::setChanged, this, [this] {
        showLibrary();
        emit toolSetChanged();
    });
    connect(&tools, &ToolRegister::modelWanted, this, [this] {
        if (workspace() != Model) // else nothing changes, also not what is open
            setWorkspace(Model);
    });
    connect(&tools, &ToolRegister::activeChanged, this, [this] {
        if (!m_tools.active().isEmpty())
            m_viewport->modes().set(ViewMode::Select); // a tool needs the left button
        showSelection();
    });
    connect(&m_viewport->modes(), &ViewModes::changed, this, &WorkspaceFrame::showSelection);
    connect(m_area, &PanelArea::panelsChanged, this, &WorkspaceFrame::showSelection);
    connect(m_area, &PanelArea::panelsChanged, this, &WorkspaceFrame::arrangeFocus); // panels that change place leave the chain
    connect(m_area, &PanelArea::panelsChanged, m_viewport, qOverload<>(&QWidget::update)); // the words on the parts keep off an open panel
    connect(&selection, &Selection::changed, this, &WorkspaceFrame::showSelection);
    connect(&tools, &ToolRegister::changed, this, &WorkspaceFrame::showSelection);
    connect(&project, &Project::changed, this, &WorkspaceFrame::showProject);
    connect(&project, &Project::opened, this, &WorkspaceFrame::start);
    connect(&settings, &Settings::guidedChanged, this, &WorkspaceFrame::showSelection);
    connect(&settings, &Settings::hintsChanged, this, &WorkspaceFrame::showSelection);
    connect(&settings, &Settings::allToolsChanged, this, [this] {
        m_toolBar->setAll(m_choices.showsAllTools());
        m_type->showType();
    });
    connect(&settings, &Settings::shrunkGroupsChanged, this, [this] { m_toolBar->setShrunk(m_choices.shrunkGroups()); });
    connect(m_toolBar, &ToolBar::shrunkWanted, &settings, &Settings::setShrunkGroups);
    connect(&settings, &Settings::picturesChanged, this, [this] { m_toolBar->setPictures(m_choices.showsPictures()); });
    connect(m_toolBar, &ToolBar::picturesWanted, &settings, &Settings::setShowsPictures);
    connect(m_search, &CommandSearch::settingWanted, this, &WorkspaceFrame::settingWanted);
    connect(m_search, &CommandSearch::toolWanted, this, [this](const QString &tool) {
        setWorkspace(Model); // where all tools are, so far
        m_viewport->setFocus();
        m_tools.start(tool);
    });
    connect(&types, &ProjectTypes::changed, this, &WorkspaceFrame::showProject); // after the type chip has forgotten its menu
    showBars();
    whenScaled(*this, [this] { showBars(); }); // a tab's own bar takes the toolbar's new height
    connect(m_toolBar, &ToolBar::toolsShown, this, &WorkspaceFrame::giveToolbarPlace); // also with pictures or in a low window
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
    const auto mine = [this](const WorkspaceMode *mode) {
        const auto *object = dynamic_cast<const QObject *>(mode);
        return object && object->parent() == this; // others have another owner
    };
    for (;;) { // the list is read again each time, as a mode takes itself off it, and those that it owns too
        const auto modes = m_modes.all();
        const auto last = std::find_if(modes.rbegin(), modes.rend(), mine);
        if (last == modes.rend())
            break;
        delete *last;
    }
}

const QString &WorkspaceFrame::toolSet() const { return m_toolBar->set(); }

/** Makes the line with the tabs, the type and the command search. */
QWidget *WorkspaceFrame::makeTop() {
    auto *top = new QWidget;
    m_switch = new WorkspaceSwitch(this);
    auto *tabs = m_switch->tabs();
    nameScreenPart(*tabs, QLatin1StringView("SCR-SHELL-02.E1"), tr("Workspace tabs"));
    connect(m_switch, &WorkspaceSwitch::leaving, this, [this] {
        for (auto *mode : m_modes.all())
            mode->workspaceLeft();
        m_tools.endActive();
    });
    connect(m_switch, &WorkspaceSwitch::shown, this, [this](Workspace workspace) {
        m_toolBar->setWorkspace(workspaceName(workspace), workspace == Model);
        showSelection();
        emit workspaceChanged();
    });

    m_type = new TypeChip(m_project, m_types, m_choices);
    connect(m_type, &TypeChip::toolSetsWanted, this, &WorkspaceFrame::changeTypeAndSets);

    m_searchField = new SearchField;
    nameScreenPart(*m_searchField, QLatin1StringView("SCR-SHELL-02.E3"), tr("Command search"));
    m_searchField->setWords(tr("Search tools, parts, settings, help"), QKeySequence(Qt::CTRL | Qt::Key_K).toString(QKeySequence::NativeText),
                            tr("Search"));
    setScaledMaximumWidth(*m_searchField, 330);
    whenScaled(*m_searchField, [this] { m_searchField->setLeastWidth(std::min(scaled(120), 160)); }); // "Search" in large letters
    connect(m_searchField, &SearchField::searchWanted, this, &WorkspaceFrame::searchFor);

    auto *row = new TopRow(*tabs, *m_type, *m_searchField, top); // in this order, which is also that of the focus
    setScaledMargins(*row, 6, 2, 6, 2);
    setScaledSpacing(*row, 8);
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
    // The widgets of a layout and of the layouts in it, such as the two views of the Split view.
    const std::function<QList<QWidget *>(const QLayout *, const QWidget *)> widgetsIn = [&](const QLayout *layout, const QWidget *except) {
        QList<QWidget *> found;
        for (int i = 0; layout && i < layout->count(); ++i)
            if (auto *widget = layout->itemAt(i)->widget(); widget && widget != except)
                found << widget;
            else if (const auto *inner = layout->itemAt(i)->layout())
                found << widgetsIn(inner, except);
        return found;
    };
    const auto widgetsOf = [&](const QLayout *layout, const QWidget *except = nullptr) { return widgetsIn(layout, except); };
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
    if (shown != m_toolBar) {
        m_toolBar->hide();
        giveToolbarPlace();
    }
    shown->show();
}

/** Makes a tab's own bar as high as the toolbar it stands for, so that the regions stay where they are (R-TYPE-004). */
void WorkspaceFrame::giveToolbarPlace() {
    if (auto *shown = shownBar(); shown->property("takesToolbarPlace").toBool())
        shown->setFixedHeight(m_toolBar->minimumHeight());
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

/** Begins a project: in the Model workspace, and framed anew. */
void WorkspaceFrame::start() {
    for (auto *mode : m_modes.all())
        mode->projectStarted();
    m_viewport->modes().set(ViewMode::Select);
    m_switch->start();
    m_area->closePanels();
    showSelection();
}

void WorkspaceFrame::setWorkspace(Workspace workspace) { m_switch->go(workspace); }

/** Shows the type, the workspaces it has, and its library. */
void WorkspaceFrame::showProject() {
    m_type->showType();
    m_switch->showPrint(hasPrintTab(m_project));
    showLibrary();
    showSelection();
}

void WorkspaceFrame::changeTypeAndSets() { TypeDialog(m_project, m_types, this).exec(); }

void WorkspaceFrame::publishTemplate() {
    auto *dialog = new PublishDialog(m_project, *m_library, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &PublishDialog::parametersWanted, this, [this, dialog] {
        dialog->close();
        m_tools.start(QStringLiteral("parameters")); // S1: add one there first
    });
    dialog->open();
}

void WorkspaceFrame::measurePlate() {
    auto *dialog = new MeasurePlateDialog(m_project, *m_library, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->open();
}

/** The display goes into My library, and from there into the project as soon as the library was read again (DLG-ELEC-08.I3). */
void WorkspaceFrame::measureDisplay() {
    auto *dialog = new MeasureDisplayDialog(m_project, *m_library, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &QDialog::accepted, this, [this, dialog] {
        auto *once = new QObject(this);
        connect(m_library, &LibraryRail::read, once, [this, once, id = dialog->part()] {
            const auto *part = m_library->parts() ? m_library->parts()->part(id) : nullptr;
            if (!part)
                return; // it was being read already when the display was saved
            once->deleteLater();
            disconnect(m_library, nullptr, once, nullptr);
            emit m_library->insertWanted({.part = part->id, .size = part->shownSize, .mode = part->mode, .settings = {}});
        });
    });
    dialog->open();
}

void WorkspaceFrame::searchFor(const QString &text) {
    if (isVisible()) // the key also works on the start screen
        m_search->openOver(*m_searchField, workspace() == Model ? QString() : workspaceName(Model), text);
}

/** Lists the shelves of the type, or of the chosen tool set. */
void WorkspaceFrame::showLibrary() { m_library->showShelves(m_toolBar->set()); }

/** Puts a button for each choice after the hint (SCR-HELP-01.E2), when they are not there already. */
void WorkspaceFrame::showChoices(const QStringList &choices) {
    m_answers->setVisible(!choices.isEmpty());
    if (choices == m_answerTexts)
        return;
    m_answerTexts = choices;
    for (auto *old : m_answers->findChildren<QPushButton *>(Qt::FindDirectChildrenOnly)) { // one of them may be calling this
        old->setParent(nullptr);
        old->deleteLater();
    }
    for (int i = 0; i < choices.size(); ++i) {
        auto *button = new QPushButton(choices[i]);
        button->setObjectName(QStringLiteral("hintChoice%1").arg(i + 1));
        m_answers->layout()->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, i] {
            for (auto *mode : m_modes.all())
                if (!mode->choices().isEmpty()) { // the one that offers them now
                    mode->choose(i);
                    return;
                }
        });
    }
}

/** Writes what the hint bar and the properties say about the active tool or the selection, or what a mode says instead. */
void WorkspaceFrame::showSelection() {
    m_guide->refresh();
    const auto *tool = m_tools.action(m_tools.active());
    const auto mode = m_viewport->modes().mode();
    std::optional<QString> said, named, described; // the first mode that has a say wins; the last one always has
    const WorkspaceMode *saying = nullptr;
    QStringList choices;
    bool needed = false, escapes = false;
    for (const auto *each : m_modes.all()) {
        needed = needed || each->hintIsNeeded();
        escapes = escapes || each->wantsEscape();
        if (!said) {
            said = each->hint();
            saying = said ? each : nullptr;
        }
        if (choices.isEmpty())
            choices = each->choices();
        if (!named)
            named = each->name();
        if (!described)
            described = each->properties();
    }
    m_escape->setEnabled(mode != ViewMode::Select || tool || escapes || m_area->isPanelOpen()); // otherwise the viewport takes Esc
    QString hint;
    if (mode != ViewMode::Select) // what is on and how to leave it is said to everybody
        hint = mode == ViewMode::Pan ? tr("Drag to pan · Esc to stop") : tr("Drag to orbit · Esc to stop");
    else if (said) // with the key of the tool, as with each of its hints (R-APP-016 C1)
        hint = m_guide->hintOf(*saying, *said, needed, tool ? tool->shortcut().toString(QKeySequence::NativeText) : QString());
    for (const auto *each : m_modes.all())
        if (auto *picture = each->besideHint())
            picture->setVisible(each == saying && !hint.isEmpty());
    m_hint->showText(hint);
    showChoices(choices.mid(0, 3));

    m_what->setText(tool ? tool->iconText() : named.value_or(QString())); // a tool wins over the name a mode gives
    m_what->setVisible(!m_what->text().isEmpty());
    m_settings->setText(described.value_or(QString()));
    m_settings->setVisible(!m_settings->text().isEmpty());
}

void WorkspaceFrame::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    m_area->setNarrow(event->size().width() < scaled(NARROW));
}
