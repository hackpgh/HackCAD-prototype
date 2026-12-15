#include "parameters_panel.h"

#include "cards.h"
#include "delete_parameter_dialog.h"
#include "interface_scale.h"
#include "lock.h"
#include "paste_parameters_dialog.h"
#include "screen_part.h"
#include "short_label.h"
#include "sketch_command.h"
#include "theme.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QSet>
#include <QSignalBlocker>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <utility>

namespace {

enum Column { NAME, VALUE, RESULT, USES };

constexpr int PARAMETER = Qt::UserRole;   ///< The ID of the parameter in a row that can be changed.
constexpr int KEY = Qt::UserRole + 1;     ///< Which heading it is, to keep it closed; empty for a row.
constexpr int READ_ONLY = Qt::UserRole + 2; ///< Why nothing in the row can be changed here; empty when it can.

/** How often something is used, as a screen reader says it. */
QString usesSpoken(qsizetype uses) {
    return uses == 0   ? ParametersPanel::tr("not used")
           : uses == 1 ? ParametersPanel::tr("used once")
                       : ParametersPanel::tr("used %1 times").arg(uses);
}

/** The rows below an item, at any depth. */
void forRowsIn(const QTreeWidgetItem *item, const std::function<void(const QTreeWidgetItem &)> &call) {
    call(*item);
    for (int i = 0; i < item->childCount(); ++i)
        forRowsIn(item->child(i), call);
}

} // namespace

ParametersPanel::ParametersPanel(Project &project, Selection &selection, QWidget &view, bool needsWindow)
    : QFrame(&view), m_project(project), m_selection(selection), m_tree(new QTreeWidget),
      m_empty(quietLabel(tr("No named values yet"))), m_message(new QLabel), m_menu(new QMenu(this)) {
    nameScreenPart(*this, QLatin1StringView("SCR-PARAM-01"), tr("Parameters"));
    if (needsWindow) { // over a picture that the graphics card draws into the view's own window
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
    }
    setFrameShape(QFrame::StyledPanel);
    setAutoFillBackground(true);
    setCursor(Qt::ArrowCursor);

    nameScreenPart(*m_tree, QLatin1StringView("SCR-PARAM-01.E2"), tr("Parameters"));
    m_tree->setHeaderLabels({tr("Name"), tr("Value"), tr("Result"), tr("Uses")});
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tree->setTextElideMode(Qt::ElideRight);
    m_tree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionsMovable(false);
    for (const auto column : {NAME, VALUE, RESULT})
        m_tree->header()->setSectionResizeMode(column, QHeaderView::Stretch);
    m_tree->header()->setSectionResizeMode(USES, QHeaderView::ResizeToContents);
    m_tree->installEventFilter(this);
    m_empty->setObjectName(QStringLiteral("noParameters"));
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
    layout->addWidget(m_message);
    layout->addWidget(makeBottom());
    makeRoomToHit(*this);
    hide();

    connect(m_menu, &QMenu::aboutToShow, this, &ParametersPanel::fillMenu);
    connect(m_tree, &QTreeWidget::customContextMenuRequested, this,
            [this](const QPoint &at) { m_menu->popup(m_tree->viewport()->mapToGlobal(at)); });
    for (const auto signal : {&QTreeWidget::itemExpanded, &QTreeWidget::itemCollapsed})
        connect(m_tree, signal, this, &ParametersPanel::placeLater);
    connect(&project, &Project::changed, this, [this] {
        if (!isHidden())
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
    auto *row = new QHBoxLayout(top);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*row, 8);
    auto *add = new QPushButton(tr("+ Add"));
    nameScreenPart(*add, QLatin1StringView("SCR-PARAM-01.E1"), tr("Add a parameter"));
    add->setEnabled(false);
    add->setToolTip(tr("Adding a value here comes in a later version"));
    add->setAccessibleDescription(add->toolTip());
    row->addWidget(boldLabel(tr("Parameters")));
    row->addStretch(1);
    row->addWidget(add);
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
    auto *paste = new QPushButton(tr("Paste set…")), *done = new QPushButton(tr("Done"));
    nameScreenPart(*paste, QLatin1StringView("SCR-PARAM-01.E12"), tr("Paste set…"));
    paste->setToolTip(tr("Add the values that were copied in another project"));
    nameScreenPart(*done, QLatin1StringView("SCR-PARAM-01.E9"), tr("Done"));
    connect(paste, &QPushButton::clicked, this, &ParametersPanel::paste);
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
    showAll();
    m_tree->setFocus();
}

void ParametersPanel::close() {
    const auto *focused = window()->focusWidget();
    const bool had = focused && (focused == this || isAncestorOf(focused));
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

/** In the list, the keys for copying, pasting and deleting are for its values, not for the model. */
bool ParametersPanel::eventFilter(QObject *watched, QEvent *event) {
    if (watched == parentWidget() && event->type() == QEvent::Resize)
        placeLater();
    if (watched != m_tree || (event->type() != QEvent::ShortcutOverride && event->type() != QEvent::KeyPress))
        return QFrame::eventFilter(watched, event);
    auto *key = static_cast<QKeyEvent *>(event);
    const bool copies = key->matches(QKeySequence::Copy), pastes = key->matches(QKeySequence::Paste);
    const bool removes = key->key() == Qt::Key_Delete || key->key() == Qt::Key_Backspace;
    const bool asks = key->key() == Qt::Key_Menu || (key->key() == Qt::Key_F10 && key->modifiers() == Qt::ShiftModifier);
    if (!copies && !pastes && !removes && !asks)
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
        if (child != this && child->isVisible() && !child->testAttribute(Qt::WA_TransparentForMouseEvents) && child->x() > room.width() / 2)
            right = std::min(right, child->x() - margin);
    const int width = std::max(1, std::min(scaled(676), right - margin));
    resize(width, height());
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

/** Lists the values again; headings that were closed stay closed, and the same rows stay chosen. */
void ParametersPanel::showAll() {
    QSet<QString> closed, selected;
    QString current;
    for (QTreeWidgetItemIterator it(m_tree); *it; ++it) {
        const auto key = (*it)->data(NAME, KEY).toString(), id = (*it)->data(NAME, PARAMETER).toString();
        if (!key.isEmpty() && !(*it)->isExpanded())
            closed << key;
        if ((*it)->isSelected())
            selected << key + id;
        if (*it == m_tree->currentItem())
            current = key + id;
    }
    m_parameters = readParameters(m_project);
    {
        const QSignalBlocker quiet(m_tree);
        m_tree->clear();
        QHash<QString, QTreeWidgetItem *> headings;
        const auto heading = [&](QTreeWidgetItem *above, const QString &key, const QString &text, const QString &why = {}) {
            auto *&there = headings[key];
            if (!there)
                there = addHeading(above, key, text, why);
            return there;
        };
        const auto list = [&](const QString &scope, const QString &name) {
            for (const auto &parameter : std::as_const(m_parameters)) {
                if (parameter.scope != scope || parameter.exposed)
                    continue;
                auto *under = heading(nullptr, scope, name);
                if (!parameter.group.isEmpty())
                    under = heading(under, scope + QLatin1Char('/') + parameter.group, parameter.group);
                addRow(under, parameter, name);
            }
        };
        list(PROJECT_SCOPE, tr("Project"));
        for (const auto &part : m_project.parts())
            list(part.id, part.name);
        const auto outside = readOutsideValues(m_project);
        for (const auto &value : outside)
            if (value.scope.isEmpty())
                addOutside(heading(nullptr, QStringLiteral("printer"), tr("Printer"), tr("Set in the printer profile %1").arg(value.source)), value, {});
        for (const auto &value : outside)
            for (const auto &part : m_project.parts())
                if (part.id == value.scope) {
                    auto *material = heading(nullptr, QStringLiteral("material"), tr("Material"), tr("Set in the stock of each part"));
                    addOutside(heading(material, QStringLiteral("material/") + part.id, part.name, tr("Set in the stock of the part %1").arg(part.name)),
                               value, part.name);
                }
        for (const auto &part : m_project.parts())
            for (const auto &parameter : std::as_const(m_parameters))
                if (parameter.exposed && parameter.scope == part.id) {
                    auto *library = heading(nullptr, QStringLiteral("library"), tr("Library parts"));
                    addRow(heading(library, QStringLiteral("library/") + part.id, part.name), parameter, part.name);
                }
        m_tree->expandAll();
        for (QTreeWidgetItemIterator it(m_tree); *it; ++it) {
            const auto key = (*it)->data(NAME, KEY).toString(), id = (*it)->data(NAME, PARAMETER).toString();
            if (key.isEmpty() && id.isEmpty())
                continue;
            if (key + id == current)
                m_tree->setCurrentItem(*it, NAME, QItemSelectionModel::NoUpdate);
            (*it)->setSelected(selected.contains(key + id));
        }
        for (auto *one : std::as_const(headings))
            one->setExpanded(!closed.contains(one->data(NAME, KEY).toString()));
    }
    if (!m_tree->currentItem() && m_tree->topLevelItemCount() > 0)
        m_tree->setCurrentItem(m_tree->topLevelItem(0), NAME, QItemSelectionModel::NoUpdate); // so that the arrow keys start somewhere
    m_empty->setVisible(m_parameters.isEmpty());
    placeLater();
}

QTreeWidgetItem *ParametersPanel::addHeading(QTreeWidgetItem *above, const QString &key, const QString &text, const QString &why) {
    auto *row = above ? new QTreeWidgetItem(above) : new QTreeWidgetItem(m_tree);
    row->setText(NAME, text);
    row->setToolTip(NAME, why.isEmpty() ? text : text + QLatin1Char('\n') + why);
    row->setData(NAME, KEY, key);
    row->setData(NAME, READ_ONLY, why);
    auto letters = m_tree->font();
    letters.setBold(true);
    row->setFont(NAME, letters);
    if (!why.isEmpty()) {
        row->setIcon(NAME, lockIcon(*this));
        row->setData(NAME, Qt::AccessibleTextRole, tr("%1, read-only. %2").arg(text, why));
    }
    row->setFirstColumnSpanned(true);
    return row;
}

/** Fills the cells of a row. */
void ParametersPanel::setTexts(QTreeWidgetItem *row, const ParameterShown &value, const QString &result) const {
    row->setText(NAME, value.name);
    row->setText(VALUE, value.text);
    row->setText(RESULT, result);
    row->setText(USES, QString::number(value.uses.size()));
    row->setTextAlignment(USES, Qt::AlignRight | Qt::AlignVCenter);
    for (const auto column : {NAME, VALUE, RESULT})
        row->setToolTip(column, row->text(column));
    QStringList places;
    for (const auto &use : value.uses)
        places << placeOf(use);
    row->setToolTip(USES, places.isEmpty() ? tr("Nothing uses it") : places.join(QLatin1Char('\n')));
}

/** Adds a parameter under a heading; `where` is the name of its part. */
void ParametersPanel::addRow(QTreeWidgetItem *heading, const ParameterShown &parameter, const QString &where) {
    auto *row = new QTreeWidgetItem(heading);
    const bool wrong = !parameter.result.reason.isEmpty();
    const auto result = wrong ? parameter.last : parameter.result.shown;
    setTexts(row, parameter, result);
    row->setData(NAME, PARAMETER, parameter.id);
    auto spoken = tr("%1, %2, %3").arg(parameter.name, result.isEmpty() ? tr("no value") : result, usesSpoken(parameter.uses.size()));
    if (parameter.exposed)
        row->setToolTip(NAME, tr("Formulas use it as %1").arg(where + QLatin1Char('.') + parameter.name));
    QList<std::pair<QString, bool>> notes;
    if (wrong) {
        const auto colour = wrongColour(palette());
        for (const auto column : {NAME, VALUE, RESULT})
            row->setForeground(column, colour);
        if (!parameter.last.isEmpty())
            row->setToolTip(RESULT, tr("%1, the last value that it had").arg(parameter.last));
        notes.append({parameter.result.reason, true});
    }
    if (!parameter.hides.isEmpty())
        notes.append({tr("Used in %1 instead of the project's %2").arg(where, parameter.hides), false});
    for (const auto &[text, isWrong] : std::as_const(notes)) {
        addNote(heading, text, isWrong);
        spoken += QStringLiteral(". ") + text;
    }
    row->setData(NAME, Qt::AccessibleTextRole, spoken);
}

/** Adds a line below a row that says something about it. */
void ParametersPanel::addNote(QTreeWidgetItem *heading, const QString &text, bool wrong) {
    auto *note = new QTreeWidgetItem(heading);
    note->setFlags(Qt::ItemIsEnabled | Qt::ItemNeverHasChildren);
    note->setText(NAME, text);
    note->setToolTip(NAME, text);
    note->setForeground(NAME, wrong ? wrongColour(palette()) : palette().color(QPalette::PlaceholderText));
    note->setFirstColumnSpanned(true);
}

/** Adds a value that only its source can change, with the way there. */
void ParametersPanel::addOutside(QTreeWidgetItem *heading, const ParameterShown &value, const QString &part) {
    auto *row = new QTreeWidgetItem(heading);
    const bool wrong = !value.result.reason.isEmpty();
    setTexts(row, value, {});
    const auto why = part.isEmpty() ? tr("Set in the printer profile %1").arg(value.source)
                                    : tr("Set in the stock %1 of the part %2").arg(value.source, part);
    row->setData(NAME, READ_ONLY, why);
    row->setIcon(NAME, lockIcon(*this));
    for (const auto column : {NAME, VALUE, RESULT, USES})
        row->setForeground(column, palette().color(QPalette::PlaceholderText));
    for (const auto column : {NAME, VALUE, RESULT})
        row->setToolTip(column, why);
    row->setData(NAME, Qt::AccessibleTextRole,
                 tr("%1, %2, %3, read-only. %4").arg(value.name, value.result.shown, usesSpoken(value.uses.size()), why));
    if (wrong)
        addNote(heading, value.result.reason, true);

    auto *cell = new QWidget;
    cell->setToolTip(why);
    auto *line = new QHBoxLayout(cell);
    setScaledMargins(*line, 4, 1, 2, 1);
    setScaledSpacing(*line, 6);
    auto *result = new ShortLabel(ShortLabel::Takes);
    result->setForegroundRole(QPalette::PlaceholderText);
    result->showText(value.result.shown);
    auto *from = new QToolButton;
    const auto source = tr("From %1").arg(value.source);
    nameScreenPart(*from, QLatin1StringView("SCR-PARAM-01.E6"), source);
    from->setAutoRaise(true);
    from->setText(from->fontMetrics().elidedText(source, Qt::ElideRight, scaled(136)));
    from->setEnabled(false);
    from->setToolTip(source + QLatin1Char('\n') + (part.isEmpty() ? tr("Opening the printer profile from here comes in a later version")
                                                                : tr("Opening the stock from here comes in a later version")));
    from->setAccessibleDescription(from->toolTip());
    line->addWidget(result, 1);
    line->addWidget(from);
    m_tree->setItemWidget(row, RESULT, cell);
}

/** The IDs of the chosen parameters, and of those under the chosen headings, in the order of the list. */
QStringList ParametersPanel::chosen() const {
    QStringList ids;
    auto items = m_tree->selectedItems();
    if (items.isEmpty() && m_tree->currentItem())
        items = {m_tree->currentItem()};
    for (const auto *item : std::as_const(items))
        forRowsIn(item, [&](const QTreeWidgetItem &row) {
            if (const auto id = row.data(NAME, PARAMETER).toString(); !id.isEmpty() && !ids.contains(id))
                ids << id;
        });
    return ids;
}

/** The parameter in the only chosen row; null when that is something else. */
const ParameterShown *ParametersPanel::onlyChosen() const {
    const auto items = m_tree->selectedItems();
    const auto *item = items.size() == 1 ? items.first() : items.isEmpty() ? m_tree->currentItem() : nullptr;
    const auto id = item ? item->data(NAME, PARAMETER).toString() : QString();
    const auto found = std::find_if(m_parameters.begin(), m_parameters.end(), [&](const auto &one) { return one.id == id; });
    return id.isEmpty() || found == m_parameters.end() ? nullptr : &*found;
}

/** Why nothing can be done with one value now; empty when it can. */
QString ParametersPanel::whyNotOne() const {
    if (onlyChosen())
        return {};
    const auto items = m_tree->selectedItems();
    const auto *item = items.size() == 1 ? items.first() : m_tree->currentItem();
    const auto why = items.size() < 2 && item ? item->data(NAME, READ_ONLY).toString() : QString();
    return why.isEmpty() ? tr("Choose one value first") : why;
}

/** What can be done with the chosen rows now; the rest is there too and says why not. */
void ParametersPanel::fillMenu() {
    m_menu->clear();
    for (auto *old : m_menu->findChildren<QMenu *>(Qt::FindDirectChildrenOnly))
        old->deleteLater();
    const auto why = whyNotOne();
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
    set(m_menu->addAction(tr("Rename")), "renameParameter", tr("Renaming a value here comes in a later version"));
    auto *places = new QMenu(tr("Move to"), m_menu);
    const auto *parameter = onlyChosen();
    if (parameter) {
        const auto offer = [&](const QString &scope, const QString &name) {
            auto *action = places->addAction(QString(name).replace(QLatin1Char('&'), QStringLiteral("&&")));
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
    set(m_menu->addMenu(places), "moveParameter", parameter && m_project.parts().isEmpty() ? tr("This project has no parts yet") : why);
    const auto none = chosen().isEmpty();
    auto *copy = m_menu->addAction(tr("Copy set"), this, &ParametersPanel::copySet);
    set(copy, "copySet", !none ? QString() : why.isEmpty() ? tr("Choose some values first") : why, QKeySequence(QKeySequence::Copy));
    set(m_menu->addAction(tr("Paste set…"), this, &ParametersPanel::paste), "pasteSetHere", {}, QKeySequence(QKeySequence::Paste));
    m_menu->addSeparator();
    set(m_menu->addAction(tr("Delete…"), this, &ParametersPanel::remove), "deleteParameter", why, QKeySequence(Qt::Key_Delete));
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
    const auto ids = chosen();
    if (ids.isEmpty())
        return say(whyNotOne(), true);
    QSet<QString> groups;
    for (const auto &parameter : std::as_const(m_parameters))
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

void ParametersPanel::paste() {
    QString problem;
    if (pasteParameters(m_project, QGuiApplication::clipboard()->text(), &problem, window()))
        say({}, false);
    else
        say(problem, true);
}

void ParametersPanel::remove() {
    const auto *parameter = onlyChosen();
    if (!parameter)
        return say(whyNotOne(), true);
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
