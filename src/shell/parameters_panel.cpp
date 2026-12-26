#include "parameters_panel.h"

#include "cards.h"
#include "delete_parameter_dialog.h"
#include "interface_scale.h"
#include "parameters_editor.h"
#include "parameters_tree.h"
#include "paste_parameters_dialog.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "theme.h"
#include "uses_popup.h"
#include "variant_pictures.h"
#include "variants_page.h"
#include "view_corner.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSet>
#include <QTabBar>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <initializer_list>
#include <optional>
#include <utility>

ParametersPanel::ParametersPanel(Project &project, Selection &selection, QWidget &view, bool needsWindow)
    : QFrame(&view), m_project(project), m_selection(selection), m_tree(new ParametersTree(project)),
      m_editor(new ParametersEditor(project, *m_tree)), m_empty(quietLabel({})), m_message(new QLabel), m_menu(new QMenu(this)),
      m_pictures(new VariantPictures(project, this)), m_variants(new VariantsPage(project, *m_pictures)) {
    nameScreenPart(*this, QLatin1StringView("SCR-PARAM-01"), tr("Parameters"));
    if (needsWindow) { // over a picture that the graphics card draws into the view's own window
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
    }
    setFrameShape(QFrame::StyledPanel);
    setAutoFillBackground(true);
    setCursor(Qt::ArrowCursor);

    nameScreenPart(*m_tree, QLatin1StringView("SCR-PARAM-01.E2"), tr("Parameters"));
    showsWordsFrom(*m_tree, WordsFrom::data);
    m_tree->installEventFilter(this);
    m_empty->setObjectName(QStringLiteral("noParameters"));
    m_empty->setWordWrap(true);
    m_message->setObjectName(QStringLiteral("parametersMessage"));
    m_message->setTextFormat(Qt::PlainText);
    m_message->setWordWrap(true);
    m_message->hide();
    m_menu->setObjectName(QStringLiteral("parametersMenu"));
    m_menu->setToolTipsVisible(true);

    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 10);
    setScaledSpacing(*layout, 8);
    layout->addWidget(makeTop());
    layout->addWidget(m_empty);
    layout->addWidget(m_tree, 1);
    layout->addWidget(m_variants, 1);
    layout->addWidget(m_message);
    layout->addWidget(makeBottom());
    makeRoomToHit(*this);
    m_variants->hide();
    hide();

    connect(m_menu, &QMenu::aboutToShow, this, &ParametersPanel::fillMenu);
    connect(m_tree, &QTreeWidget::customContextMenuRequested, this,
            [this](const QPoint &at) { m_menu->popup(m_tree->viewport()->mapToGlobal(at)); });
    for (const auto signal : {&QTreeWidget::itemExpanded, &QTreeWidget::itemCollapsed})
        connect(m_tree, signal, this, &ParametersPanel::placeLater);
    connect(m_tree, &ParametersTree::laidOut, this, &ParametersPanel::showEmpty);
    connect(m_tree, &ParametersTree::editWanted, this, [this](const QString &parameter, ParametersTree::Column column) {
        if (column == ParametersTree::NAME)
            m_editor->rename(parameter);
        else
            m_editor->editValue(parameter);
    });
    connect(m_tree, &ParametersTree::renameWanted, this, [this](const ParameterPlace &group) { m_editor->rename(group); });
    connect(m_tree, &ParametersTree::switched, this, &ParametersPanel::switchOver);
    connect(m_tree, &ParametersTree::stockWanted, this, &ParametersPanel::stockWanted);
    connect(m_tree, &ParametersTree::dropped, this, &ParametersPanel::arrange);
    connect(m_editor, &ParametersEditor::said, this, &ParametersPanel::say);
    connect(m_editor, &ParametersEditor::allWanted, m_find, &QLineEdit::clear);
    connect(m_editor, &ParametersEditor::resized, this, &ParametersPanel::placeLater);
    connect(m_variants, &VariantsPage::resized, this, &ParametersPanel::placeLater);
    connect(m_variants, &VariantsPage::valuesWanted, this, [this] { showTab(0); });
    connect(&project, &Project::changed, this, [this] {
        if (!isHidden() && !showsVariants())
            showAll();
    });
    view.installEventFilter(this);
    whenScaled(*this, [this] {
        if (!isHidden())
            showAll(); // the padlocks are pictures of one size
    });
}

QWidget *ParametersPanel::makeTop() {
    auto *top = new QWidget;
    m_top = new QBoxLayout(QBoxLayout::LeftToRight, top);
    m_top->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_top, 8);
    auto *what = new QHBoxLayout, *ways = new QHBoxLayout;
    for (auto *row : {what, ways})
        setScaledSpacing(*row, 8);
    auto *tabs = m_tabs = new QTabBar;
    nameScreenPart(*tabs, QLatin1StringView("SCR-PARAM-01.E8"), tr("Values or variants"));
    tabs->setDrawBase(false);
    tabs->setExpanding(false);
    tabs->setUsesScrollButtons(false); // two tabs need all their room: with wide letters the search goes below them instead (#219)
    tabs->setElideMode(Qt::ElideNone);
    tabs->addTab(tr("Values"));
    tabs->addTab(tr("Variants"));
    tabs->setTabToolTip(1, tr("Several sets of values for one project, like sizes of a bin"));
    connect(tabs, &QTabBar::currentChanged, this, &ParametersPanel::switchTab);
    m_find = new QLineEdit;
    nameScreenPart(*m_find, QLatin1StringView("SCR-PARAM-01.E7"), tr("Find a parameter"));
    m_find->setPlaceholderText(tr("Find a parameter"));
    m_find->setClearButtonEnabled(true);
    m_find->installEventFilter(this);
    setScaledMinimumWidth(*m_find, 110);
    m_add = new QPushButton(tr("+ Add"));
    nameScreenPart(*m_add, QLatin1StringView("SCR-PARAM-01.E1"), tr("Add a parameter"));
    m_add->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed); // the search has what is left
    m_add->setToolTip(tr("Type a name, Enter, a value, Enter"));
    connect(m_find, &QLineEdit::textChanged, m_tree, &ParametersTree::find);
    connect(m_find, &QLineEdit::textChanged, this, &ParametersPanel::placeLater);
    connect(m_add, &QPushButton::clicked, this, [this] { m_editor->add(m_tree->currentPlace()); });
    what->addWidget(boldLabel(tr("Parameters")));
    what->addWidget(tabs);
    what->addStretch(1);
    ways->addWidget(m_find, 1);
    ways->addWidget(m_add);
    m_top->addLayout(what);
    m_top->addLayout(ways, 1);
    return top;
}

QWidget *ParametersPanel::makeBottom() {
    auto *bottom = new QWidget;
    auto *row = new QHBoxLayout(bottom);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*row, 8);
    m_more = new QToolButton;
    m_more->setText(tr("More ▾"));
    nameScreenPart(*m_more, QLatin1StringView("SCR-PARAM-01.E11"), tr("More for the chosen values"));
    m_more->setFocusPolicy(Qt::StrongFocus);
    m_more->setPopupMode(QToolButton::InstantPopup);
    m_more->setMenu(m_menu);
    whenScaled(*m_more, [this] { m_more->setStyleSheet(QStringLiteral("QToolButton::menu-indicator { image: none; }")); });
    auto *paste = m_paste = new QPushButton(tr("Paste set…"));
    auto *done = new QPushButton(tr("Done"));
    nameScreenPart(*paste, QLatin1StringView("SCR-PARAM-01.E12"), tr("Paste set…"));
    paste->setToolTip(tr("Add the values that were copied in another project"));
    nameScreenPart(*done, QLatin1StringView("SCR-PARAM-01.E9"), tr("Done"));
    connect(paste, &QPushButton::clicked, this, [this] { this->paste(); });
    connect(done, &QPushButton::clicked, this, &ParametersPanel::doneWanted);
    row->addWidget(m_more);
    row->addWidget(paste);
    row->addStretch(1);
    row->addWidget(done);
    return bottom;
}

void ParametersPanel::open() {
    say({}, false);
    show();
    raise();
    if (showsVariants()) {
        switchTab();
        return;
    }
    showAll();
    if (m_editor->resume()) // what was being typed when it was closed
        return;
    if (m_tree->parameters().isEmpty())
        m_add->setFocus();
    else
        m_tree->setFocus();
}

bool ParametersPanel::showsVariants() const { return m_tabs->currentIndex() == 1; }

void ParametersPanel::showTab(int tab) {
    if (m_tabs->currentIndex() == tab)
        switchTab();
    else
        m_tabs->setCurrentIndex(tab); // switchTab()
}

/** The Values tab has the list and what works on it; the Variants tab its page, which is wider (SCR-PARAM-03). */
void ParametersPanel::switchTab() {
    const bool variants = showsVariants();
    for (QWidget *values : std::initializer_list<QWidget *>{m_find, m_add, m_tree, m_more, m_paste})
        values->setVisible(!variants);
    m_message->hide();
    m_variants->setVisible(variants);
    m_pictures->setWanted(variants && !isHidden());
    if (!variants)
        m_variants->stopShowingAll();
    if (isHidden())
        return;
    if (variants) {
        m_empty->hide();
        m_variants->showAll();
        placeLater();
        return;
    }
    showAll();
    m_tree->setFocus();
}

void ParametersPanel::showParameter(const QString &parameter) {
    showTab(0);
    m_find->clear();
    showAll();
    if (m_tree->choose(parameter))
        m_tree->setFocus();
}

/** Lists the values again. */
void ParametersPanel::showAll() {
    m_tree->showAll();
    placeLater();
}

/** Says why the list has no rows. */
void ParametersPanel::showEmpty() {
    if (showsVariants())
        return;
    const auto text = m_tree->findsNothing()         ? tr("No name has \"%1\" in it").arg(m_find->text().trimmed())
                      : m_tree->parameters().isEmpty() ? tr("No named values yet · Add your main sizes first, like width or wall")
                                                       : QString();
    if (text == m_empty->text() && m_empty->isHidden() == text.isEmpty())
        return;
    m_empty->setText(text);
    m_empty->setVisible(!text.isEmpty());
    placeLater();
}

void ParametersPanel::close() {
    const auto *focused = window()->focusWidget();
    const bool had = focused && (focused == this || isAncestorOf(focused));
    m_variants->stopShowingAll();
    m_pictures->setWanted(false);
    hide();
    if (had)
        parentWidget()->setFocus();
}

/** What happens over the panel is not for the view below it. */
bool ParametersPanel::event(QEvent *event) {
    const bool taken = QFrame::event(event);
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
    case QEvent::MouseMove:
    case QEvent::Wheel:
    case QEvent::ContextMenu:
    case QEvent::NativeGesture:
        event->accept();
        return true;
    case QEvent::KeyPress:
        if (static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape)
            return taken;
        event->accept();
        return true;
    default: return taken;
    }
}

/** In the search, Esc empties it first, and Enter and Down go to what it found. */
bool ParametersPanel::findPressed(QEvent &event) {
    if (event.type() != QEvent::ShortcutOverride && event.type() != QEvent::KeyPress)
        return false;
    const int key = static_cast<QKeyEvent &>(event).key();
    const bool empties = key == Qt::Key_Escape && !m_find->text().isEmpty();
    const bool goes = key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Down;
    if (!empties && !goes)
        return false;
    event.accept();
    if (event.type() == QEvent::ShortcutOverride)
        return true;
    if (empties) {
        m_find->clear();
        return true;
    }
    if (!m_find->text().isEmpty())
        m_tree->chooseFirst();
    m_tree->setFocus();
    return true;
}

/** In the list, the keys for copying, pasting and deleting are for its values, not for the model. */
bool ParametersPanel::eventFilter(QObject *watched, QEvent *event) {
    if (watched == parentWidget() && event->type() == QEvent::Resize)
        placeLater();
    if (watched == m_find)
        return findPressed(*event) || QFrame::eventFilter(watched, event);
    if (watched != m_tree || (event->type() != QEvent::ShortcutOverride && event->type() != QEvent::KeyPress))
        return QFrame::eventFilter(watched, event);
    auto *key = static_cast<QKeyEvent *>(event);
    const bool copies = key->matches(QKeySequence::Copy), pastes = key->matches(QKeySequence::Paste);
    const bool removes = key->key() == Qt::Key_Delete || key->key() == Qt::Key_Backspace;
    const bool asks = key->key() == Qt::Key_Menu || (key->key() == Qt::Key_F10 && key->modifiers() == Qt::ShiftModifier);
    const bool moves = key->modifiers().testFlag(Qt::AltModifier) && (key->key() == Qt::Key_Up || key->key() == Qt::Key_Down);
    if (!copies && !pastes && !removes && !asks && !moves)
        return QFrame::eventFilter(watched, event);
    event->accept();
    if (event->type() == QEvent::ShortcutOverride)
        return true;
    if (copies)
        copySet();
    else if (pastes)
        paste();
    else if (removes)
        remove();
    else if (moves)
        moveBy(key->key() == Qt::Key_Up);
    else
        m_menu->popup(m_more->mapToGlobal(QPoint(0, m_more->height())));
    return true;
}

void ParametersPanel::changeEvent(QEvent *event) {
    QFrame::changeEvent(event);
    if (event->type() == QEvent::PaletteChange && !isHidden())
        QMetaObject::invokeMethod(this, &ParametersPanel::showAll, Qt::QueuedConnection); // the rows have colours of their own
}

/** The buttons over the view move after the view itself did, and the panel keeps off them. */
void ParametersPanel::placeLater() {
    place();
    QMetaObject::invokeMethod(this, &ParametersPanel::place, Qt::QueuedConnection);
}

void ParametersPanel::place() {
    if (isHidden())
        return;
    const auto room = parentWidget()->size();
    const int margin = scaled(12);
    int right = room.width() - margin;
    for (const auto *child : parentWidget()->findChildren<QWidget *>(Qt::FindDirectChildrenOnly))
        if (child != this && child->isVisible() && child->x() > room.width() / 2
            && (!child->testAttribute(Qt::WA_TransparentForMouseEvents) || qobject_cast<const ViewCorner *>(child))) // its buttons take clicks
            right = std::min(right, child->x() - margin);
    const int width = std::max(1, std::min(scaled(showsVariants() ? 900 : 676), right - margin));
    resize(width, height());
    // The search goes under the title when both do not fit beside each other.
    const auto margins = layout()->contentsMargins();
    const int beside = m_top->itemAt(0)->minimumSize().width() + m_top->itemAt(1)->minimumSize().width() + m_top->spacing();
    m_top->setDirection(beside <= width - margins.left() - margins.right() - 2 * frameWidth() ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    layout()->activate();
    int rows = m_tree->header()->sizeHint().height() + 2 * m_tree->frameWidth();
    for (auto index = m_tree->model()->index(0, 0); index.isValid(); index = m_tree->indexBelow(index))
        rows += m_tree->visualRect(index).height();
    m_tree->setMinimumHeight(0);
    const int list = m_tree->isHidden() ? 0 : m_tree->sizeHint().height();
    const int around = layout()->hasHeightForWidth() ? layout()->totalHeightForWidth(width) : layout()->totalSizeHint().height();
    const int wanted = around - list + (m_tree->isHidden() ? 0 : rows) + scaled(2);
    setGeometry(margin, margin, width, std::max(1, std::min(wanted, room.height() - 2 * margin)));
}

/** What can be done with the chosen rows now; the rest is there too and says why not. */
void ParametersPanel::fillMenu() {
    m_menu->clear();
    for (auto *old : m_menu->findChildren<QMenu *>(Qt::FindDirectChildrenOnly))
        old->deleteLater();
    const auto why = m_tree->whyNotOne();
    const auto group = m_tree->chosenGroup();
    const auto *parameter = m_tree->onlyChosen();
    const auto ids = m_tree->chosen();
    const auto set = [](QAction *action, const char *name, const QString &reason, const QKeySequence &key = {}) {
        action->setObjectName(QLatin1StringView(name));
        action->setEnabled(reason.isEmpty());
        if (!reason.isEmpty()) {
            action->setToolTip(reason);
            action->setStatusTip(reason);
        }
        if (!key.isEmpty())
            action->setText(action->text() + QLatin1Char('\t') + key.toString(QKeySequence::NativeText));
    };
    auto *rename = m_menu->addAction(tr("Rename"), this, [this, group, id = parameter ? parameter->id : QString()] {
        if (group)
            m_editor->rename(*group);
        else
            m_editor->rename(id);
    });
    set(rename, "renameParameter", group ? QString() : why, QKeySequence(Qt::Key_F2));
    addPlaces(parameter, why);
    addGroups(ids, why);
    for (const bool up : {true, false}) {
        auto *action = m_menu->addAction(up ? tr("Move up") : tr("Move down"), this, [this, up] { moveBy(up); });
        set(action, up ? "moveUp" : "moveDown", whyNotBy(up), QKeySequence(Qt::ALT | (up ? Qt::Key_Up : Qt::Key_Down)));
    }
    auto *uses = new QMenu(tr("Show uses"), m_menu);
    if (parameter)
        fillWithUses(*uses, m_project, {{parameter->name, parameter->uses}});
    set(m_menu->addMenu(uses), "usesOfParameter", why);
    m_menu->addSeparator();
    auto *copy = m_menu->addAction(tr("Copy set"), this, &ParametersPanel::copySet);
    set(copy, "copySet", !ids.isEmpty() ? QString() : why.isEmpty() ? tr("Choose some values first") : why, QKeySequence(QKeySequence::Copy));
    set(m_menu->addAction(tr("Paste set…"), this, [this] { paste(); }), "pasteSetHere", {}, QKeySequence(QKeySequence::Paste));
    set(m_menu->addAction(tr("Add the Gridfinity set…"), this,
                          [this] { paste(QJsonObject{{QStringLiteral("set"), QStringLiteral("Gridfinity")}}); }), // R-LIB-010 C4
        "addGridfinity", {});
    auto *publish = window()->findChild<QAction *>(QStringLiteral("projectPublish")); // DLG-LIB-01.I1
    set(m_menu->addAction(tr("Make template…"), this, [publish] { publish->trigger(); }), "makeTemplate",
        publish ? QString() : tr("Publishing needs the app's window"));
    m_menu->addSeparator();
    set(m_menu->addAction(tr("Remove group"), this, [this, group] { m_editor->removeGroup(*group); }), "removeGroup",
        group ? QString() : tr("Choose the heading of a group first"));
    set(m_menu->addAction(tr("Delete…"), this, &ParametersPanel::remove), "deleteParameter", why, QKeySequence(Qt::Key_Delete));
}

/** A text as a menu shows it, where & would mark a key. */
static QString menuText(QString text) { return text.replace(QLatin1Char('&'), QStringLiteral("&&")); }

/** Adds the project and the parts that a parameter can belong to. */
void ParametersPanel::addPlaces(const ParameterShown *parameter, const QString &why) {
    auto *places = new QMenu(tr("Move to"), m_menu);
    if (parameter) {
        const auto offer = [&](const QString &scope, const QString &name) {
            auto *action = places->addAction(menuText(name));
            action->setData(scope);
            action->setCheckable(true);
            action->setChecked(parameter->scope == scope);
            action->setEnabled(parameter->scope != scope);
            connect(action, &QAction::triggered, this, [this, id = parameter->id, scope] { move(id, scope); });
        };
        offer(PROJECT_SCOPE, tr("Project"));
        for (const auto &part : m_project.parts())
            offer(part.id, part.name);
    }
    auto *action = m_menu->addMenu(places);
    const auto reason = parameter && m_project.parts().isEmpty() ? tr("This project has no parts yet") : why;
    action->setObjectName(QStringLiteral("moveParameter"));
    action->setEnabled(reason.isEmpty());
    action->setToolTip(reason);
}

/** Adds the groups that the chosen parameters can stand in, and the way to a new one. */
void ParametersPanel::addGroups(const QStringList &ids, const QString &why) {
    auto *groups = new QMenu(tr("Put in group"), m_menu);
    QSet<QString> scopes, now;
    bool exposed = false;
    for (const auto &id : ids) {
        const auto *one = m_tree->parameter(id);
        scopes << one->scope;
        now << one->group;
        exposed = exposed || one->exposed;
    }
    const auto reason = ids.isEmpty()       ? why.isEmpty() ? tr("Choose some values first") : why
                        : exposed           ? tr("The settings of a library part have no groups")
                        : scopes.size() > 1 ? tr("Choose values of one part first")
                                            : QString();
    if (reason.isEmpty()) {
        const auto scope = *scopes.begin();
        auto names = m_tree->groupsIn(scope);
        names.prepend({});
        for (const auto &name : std::as_const(names)) {
            auto *action = groups->addAction(name.isEmpty() ? tr("No group") : menuText(name));
            action->setData(name);
            action->setCheckable(true);
            action->setChecked(now == QSet{name});
            action->setEnabled(!action->isChecked());
            connect(action, &QAction::triggered, this, [this, ids, scope, name] { arrange(ids, scope, name, {}); });
        }
        groups->addSeparator();
        groups->addAction(tr("New group…"), this, [this, ids, scope] { m_editor->addGroup(scope, ids); })->setObjectName(QStringLiteral("putInNewGroup"));
    }
    auto *action = m_menu->addMenu(groups);
    action->setObjectName(QStringLiteral("putInGroup"));
    action->setEnabled(reason.isEmpty());
    action->setToolTip(reason);
    m_menu->addAction(tr("Add a group…"), this, [this] { m_editor->addGroup(m_tree->currentPlace().scope, {}); })->setObjectName(QStringLiteral("addGroup"));
}

/** Why the chosen row cannot go one up or down; empty when it can. */
QString ParametersPanel::whyNotBy(bool up) const {
    const auto *one = m_tree->onlyChosen();
    if (!one && !m_tree->chosenGroup())
        return m_tree->whyNotOne();
    if (one && one->exposed)
        return tr("The settings of a library part keep their order");
    return m_tree->beforeAfterMoving(up) ? QString() : up ? tr("It is the first already") : tr("It is the last already");
}

void ParametersPanel::moveBy(bool up) {
    if (const auto why = whyNotBy(up); !why.isEmpty())
        return say(why, false);
    const auto ids = m_tree->chosen();
    if (ids.isEmpty())
        return say(tr("The group has nothing in it yet"), false);
    arrange(ids, m_tree->parameter(ids.first())->scope, {}, *m_tree->beforeAfterMoving(up));
}

/** Gives parameters another place in the list, as one undo step; see ParametersTree::dropped(). */
void ParametersPanel::arrange(const QStringList &parameters, const QString &scope, const std::optional<QString> &group, const QString &before) {
    const auto step = newId();
    bool done = true, any = false;
    const auto run = [&](const QString &type, const QJsonObject &arguments) {
        done = done && m_project.execute(commandText(type, arguments, step));
        any = any || done;
    };
    for (const auto &id : parameters) {
        const auto *one = m_tree->parameter(id);
        if (!one || one->scope == scope)
            continue;
        QJsonObject arguments{{QStringLiteral("parameter"), id}};
        if (scope != PROJECT_SCOPE)
            arguments[QStringLiteral("part")] = scope;
        run(QStringLiteral("move_parameter"), arguments);
    }
    QJsonObject arguments{{QStringLiteral("parameters"), QJsonArray::fromStringList(parameters)}, {QStringLiteral("before"), before}};
    if (group)
        arguments[QStringLiteral("group")] = *group;
    run(QStringLiteral("arrange_parameters"), arguments);
    const auto why = done ? QString() : m_project.problem();
    if (!done && any)
        m_project.undo(); // all of it or nothing
    say(why, true);
}

/** Turns a yes into a no, or back. */
void ParametersPanel::switchOver(const QString &parameter) {
    const auto *one = m_tree->parameter(parameter);
    if (!one)
        return;
    const bool on = bare(one->text).compare(QLatin1StringView("yes"), Qt::CaseInsensitive) == 0;
    const QJsonObject arguments{{QStringLiteral("parameter"), parameter}, {QStringLiteral("formula"), on ? QStringLiteral("no") : QStringLiteral("yes")}};
    const bool done = m_project.execute(commandText(QStringLiteral("edit_parameter"), arguments, {}));
    say(done ? QString() : m_project.problem(), true);
}

void ParametersPanel::move(const QString &parameter, const QString &part) {
    QJsonObject arguments{{QStringLiteral("parameter"), parameter}};
    if (part != PROJECT_SCOPE)
        arguments[QStringLiteral("part")] = part;
    const bool moved = m_project.execute(commandText(QStringLiteral("move_parameter"), arguments, {}));
    say(moved ? QString() : m_project.problem(), true);
}

/** Puts the chosen values on the clipboard, under the name of their group. */
void ParametersPanel::copySet() {
    const auto ids = m_tree->chosen();
    if (ids.isEmpty())
        return say(m_tree->whyNotOne(), true);
    QSet<QString> groups;
    for (const auto &parameter : m_tree->parameters())
        if (ids.contains(parameter.id))
            groups << parameter.group;
    auto name = groups.size() == 1 ? *groups.begin() : QString();
    if (name.isEmpty())
        name = m_project.name().isEmpty() ? tr("Parameters") : m_project.name();
    const QJsonObject arguments{{QStringLiteral("parameters"), QJsonArray::fromStringList(ids)}, {QStringLiteral("name"), name}};
    QString reason;
    const auto read = m_project.query(QStringLiteral("parameter_set"), QJsonDocument(arguments).toJson(QJsonDocument::Compact), &reason);
    const auto set = QJsonDocument::fromJson(read.value_or(QByteArray())).object();
    const auto text = set[QLatin1StringView("text")].toString();
    if (text.isEmpty())
        return say(read ? set[QLatin1StringView("problem")].toString() : reason, true);
    QGuiApplication::clipboard()->setText(text);
    say(ids.size() == 1 ? tr("Copied 1 value as the set %1").arg(name) : tr("Copied %1 values as the set %2").arg(ids.size()).arg(name), false);
}

void ParametersPanel::paste(const QJsonObject &source) {
    QString problem;
    if (pasteParameters(m_project, source.isEmpty() ? QJsonObject{{QStringLiteral("text"), QGuiApplication::clipboard()->text()}} : source,
                        &problem, window()))
        say({}, false);
    else
        say(problem, true);
}

void ParametersPanel::remove() {
    const auto *parameter = m_tree->onlyChosen();
    if (!parameter)
        return say(m_tree->whyNotOne(), true);
    const bool asked = !parameter->uses.isEmpty();
    const bool gone = deleteParameter(m_project, m_selection, parameter->id, window());
    say(gone || asked ? QString() : m_project.problem(), true); // the dialog has said its own problems
}

/** Shows a line below the list, or none, and reads it to those who do not see it. */
void ParametersPanel::say(const QString &text, bool wrong) {
    auto colours = palette();
    if (wrong)
        colours.setColor(QPalette::WindowText, wrongColour(palette()));
    m_message->setPalette(colours);
    m_message->setText(text);
    m_message->setVisible(!text.isEmpty());
    placeLater();
    if (text.isEmpty())
        return;
    QAccessibleAnnouncementEvent event(this, text);
    QAccessible::updateAccessibility(&event);
}
