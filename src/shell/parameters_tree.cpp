#include "parameters_tree.h"

#include "choice_button.h"
#include "interface_scale.h"
#include "lock.h"
#include "project.h"
#include "screen_part.h"
#include "short_label.h"
#include "sketch_command.h"
#include "theme.h"
#include "uses_popup.h"
#include "translations.h"

#include <QButtonGroup>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QKeyEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QScrollBar>
#include <QSet>
#include <QSignalBlocker>
#include <QToolButton>
#include <QTreeWidgetItemIterator>

#include <algorithm>
#include <functional>
#include <optional>
#include <utility>

namespace {

constexpr auto NAME = ParametersTree::NAME;

constexpr int PARAMETER = Qt::UserRole;     ///< The ID of the parameter in a row that can be changed.
constexpr int KEY = Qt::UserRole + 1;       ///< Which heading it is, to keep it closed; empty for a row.
constexpr int READ_ONLY = Qt::UserRole + 2; ///< Why nothing in the row can be changed here; empty when it can.

const auto EMPTY_ROW = QStringLiteral("\nempty"); ///< The key of the row for a new parameter: no heading is called so.
const auto DRAGGED = QStringLiteral("application/x-hackcad-parameters");

/** How often something is used, as a screen reader says it. */
QString usesSpoken(qsizetype uses) {
    return uses == 0   ? ParametersTree::tr("not used")
           : uses == 1 ? ParametersTree::tr("used once")
                       : ParametersTree::tr("used %1 times").arg(uses);
}

/** What tells a row from all others, also after the list was made again; empty for a note. */
QString nameOfRow(const QTreeWidgetItem &row) { return row.data(NAME, KEY).toString() + row.data(NAME, PARAMETER).toString(); }

/** The rows below an item, at any depth. */
void forRowsIn(const QTreeWidgetItem *item, const std::function<void(const QTreeWidgetItem &)> &call) {
    call(*item);
    for (int i = 0; i < item->childCount(); ++i)
        forRowsIn(item->child(i), call);
}

} // namespace

ParametersTree::ParametersTree(Project &project) : m_project(project), m_uses(new UsesPopup(project, *this)), m_token(newId()) {
    setHeaderLabels({tr("Name"), tr("Value"), tr("Result"), tr("Uses")});
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setTextElideMode(Qt::ElideRight);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel); // a row is high while something is typed in it
    setContextMenuPolicy(Qt::CustomContextMenu);
    setMouseTracking(true);
    setExpandsOnDoubleClick(false); // that renames a group
    setDragDropMode(QAbstractItemView::DragDrop);
    setDefaultDropAction(Qt::MoveAction);
    invisibleRootItem()->setFlags(invisibleRootItem()->flags() & ~Qt::ItemIsDropEnabled);
    header()->setStretchLastSection(false);
    header()->setSectionsMovable(false);
    for (const auto column : {NAME, VALUE, RESULT})
        header()->setSectionResizeMode(column, QHeaderView::Stretch);
    header()->setSectionResizeMode(USES, QHeaderView::ResizeToContents);
    m_uses->setObjectName(QLatin1StringView("SCR-PARAM-01.E10"));
    connect(m_uses, &UsesPopup::wanted, this, &ParametersTree::showUses);
    for (const auto signal : {&QTreeWidget::itemExpanded, &QTreeWidget::itemCollapsed})
        connect(this, signal, this, &ParametersTree::laidOut);
    connect(this, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *row, int column) {
        if (QGuiApplication::keyboardModifiers() != Qt::NoModifier)
            return; // it chooses several
        if (column == VALUE)
            doEdit(row, VALUE);
        else if (column == USES && !row->data(NAME, PARAMETER).toString().isEmpty()) {
            m_hovered = row->data(NAME, PARAMETER).toString();
            showUses();
        }
    });
    connect(this, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *row, int column) { doEdit(row, column == NAME ? NAME : VALUE); });
}

/** Lists the values again; headings that were closed stay closed, and the same rows stay chosen. */
void ParametersTree::showAll() {
    QSet<QString> closed, selected;
    QString current;
    for (QTreeWidgetItemIterator it(this); *it; ++it) {
        const auto key = (*it)->data(NAME, KEY).toString(), id = (*it)->data(NAME, PARAMETER).toString();
        if (!key.isEmpty() && (*it)->childCount() > 0 && !(*it)->isExpanded())
            closed << key;
        if ((*it)->isSelected())
            selected << key + id;
        if (*it == currentItem())
            current = key + id;
    }
    const int scrolled = verticalScrollBar()->value();
    m_uses->stop();
    m_parameters = readParameters(m_project);
    {
        const QSignalBlocker quiet(this);
        clear();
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
            const auto headingOf = [&](const ParameterPlace &place) {
                auto *under = heading(nullptr, scope, name);
                return place.group.isEmpty() ? under : heading(under, scope + QLatin1Char('/') + place.group, place.group);
            };
            for (const auto &group : std::as_const(m_groups))
                if (group.scope == scope)
                    headingOf(group);
            if (m_empty && m_empty->scope == scope) {
                auto *row = new QTreeWidgetItem(headingOf(*m_empty));
                row->setData(NAME, KEY, EMPTY_ROW);
                row->setData(NAME, Qt::AccessibleTextRole, tr("A new parameter"));
                row->setFlags(Qt::ItemIsEnabled | Qt::ItemNeverHasChildren);
            }
        };
        list(PROJECT_SCOPE, tr("Project"));
        for (const auto &part : m_project.parts())
            list(part.id, part.name);
        const auto outside = readOutsideValues(m_project);
        for (const auto &value : outside)
            if (value.scope.isEmpty() && !isOfStock(value))
                addOutside(heading(nullptr, QStringLiteral("printer"), tr("Printer"), tr("Set in the printer profile %1").arg(value.source)), value, {});
        const auto material = [&] { return heading(nullptr, QStringLiteral("material"), tr("Material"), tr("Set in the project stock and the stock of each part")); };
        for (const auto &value : outside)
            if (value.scope.isEmpty() && isOfStock(value))
                addOutside(material(), value, {});
        for (const auto &value : outside)
            for (const auto &part : m_project.parts())
                if (part.id == value.scope) {
                    addOutside(heading(material(), QStringLiteral("material/") + part.id, part.name, tr("Set in the stock of the part %1").arg(part.name)),
                               value, part.name);
                }
        for (const auto &part : m_project.parts())
            for (const auto &parameter : std::as_const(m_parameters))
                if (parameter.exposed && parameter.scope == part.id) {
                    auto *library = heading(nullptr, QStringLiteral("library"), tr("Library parts"));
                    addRow(heading(library, QStringLiteral("library/") + part.id, part.name), parameter, part.name);
                }
        expandAll();
        for (QTreeWidgetItemIterator it(this); *it; ++it) {
            const auto key = (*it)->data(NAME, KEY).toString(), id = (*it)->data(NAME, PARAMETER).toString();
            if (key.isEmpty() && id.isEmpty())
                continue;
            if (key + id == current)
                setCurrentItem(*it, NAME, QItemSelectionModel::NoUpdate);
            (*it)->setSelected(selected.contains(key + id));
            if (key + id == m_tall)
                (*it)->setSizeHint(VALUE, {0, m_height});
        }
        for (auto *one : std::as_const(headings))
            one->setExpanded(!closed.contains(one->data(NAME, KEY).toString()));
        for (auto *row = emptyRow(); row && row->parent(); row = row->parent())
            row->parent()->setExpanded(true);
    }
    if (!currentItem() && topLevelItemCount() > 0)
        setCurrentItem(topLevelItem(0), NAME, QItemSelectionModel::NoUpdate); // so that the arrow keys start somewhere
    filter();
    executeDelayedItemsLayout();
    verticalScrollBar()->setValue(scrolled);
    emit laidOut();
}

QTreeWidgetItem *ParametersTree::addHeading(QTreeWidgetItem *above, const QString &key, const QString &text, const QString &why) {
    auto *row = above ? new QTreeWidgetItem(above) : new QTreeWidgetItem(this);
    row->setText(NAME, text);
    row->setToolTip(NAME, why.isEmpty() ? text : text + QLatin1Char('\n') + why);
    row->setData(NAME, KEY, key);
    row->setData(NAME, READ_ONLY, why);
    auto letters = font();
    letters.setBold(true);
    row->setFont(NAME, letters);
    if (!why.isEmpty()) {
        row->setIcon(NAME, lockIcon(*this));
        row->setData(NAME, Qt::AccessibleTextRole, tr("%1, read-only. %2").arg(text, why));
    }
    row->setFirstColumnSpanned(true);
    const auto own = key.section(QLatin1Char('/'), 0, 0);
    const bool takes = why.isEmpty() && own != QLatin1StringView("library");
    row->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | (takes ? Qt::ItemIsDropEnabled : Qt::NoItemFlags) |
                  (takes && above ? Qt::ItemIsDragEnabled : Qt::NoItemFlags));
    return row;
}

/** Fills the cells of a row. */
void ParametersTree::setTexts(QTreeWidgetItem *row, const ParameterShown &value, const QString &result) const {
    row->setText(NAME, value.name);
    row->setText(VALUE, value.text);
    row->setText(RESULT, result);
    row->setText(USES, QString::number(value.uses.size()));
    row->setTextAlignment(USES, Qt::AlignRight | Qt::AlignVCenter);
    for (const auto column : {NAME, VALUE, RESULT})
        row->setToolTip(column, row->text(column));
}

/** Adds a parameter under a heading; `where` is the name of its part. */
void ParametersTree::addRow(QTreeWidgetItem *heading, const ParameterShown &parameter, const QString &where) {
    auto *row = new QTreeWidgetItem(heading);
    const bool wrong = !parameter.result.reason.isEmpty();
    const auto result = wrong ? parameter.last : parameter.result.shown;
    setTexts(row, parameter, result);
    row->setData(NAME, PARAMETER, parameter.id);
    row->setForeground(NAME, palette().color(QPalette::LinkVisited));
    row->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemNeverHasChildren | (parameter.exposed ? Qt::NoItemFlags : Qt::ItemIsDragEnabled));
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
    if (isSwitch(parameter))
        addSwitch(row, parameter);
}

/** Whether a value is a plain yes or no, which is switched and not typed. */
bool ParametersTree::isSwitch(const ParameterShown &parameter) {
    const auto text = bare(parameter.text);
    return parameter.kind == QLatin1StringView("yes_no") &&
           (text.compare(QLatin1StringView("yes"), Qt::CaseInsensitive) == 0 || text.compare(QLatin1StringView("no"), Qt::CaseInsensitive) == 0);
}

/** Puts Yes | No in place of the text, SCR-PARAM-01.E3. The keys stay with the list, where Space switches. */
void ParametersTree::addSwitch(QTreeWidgetItem *row, const ParameterShown &parameter) {
    const bool on = bare(parameter.text).compare(QLatin1StringView("yes"), Qt::CaseInsensitive) == 0;
    auto *cell = new QWidget;
    nameScreenPart(*cell, QLatin1StringView("SCR-PARAM-01.E3"), parameter.name);
    auto *line = new QHBoxLayout(cell);
    setScaledMargins(*line, 0, 1, 0, 1);
    setScaledSpacing(*line, 2);
    auto *both = new QButtonGroup(cell);
    for (const bool yes : {true, false}) {
        auto *button = new ChoiceButton(yes ? tr("Yes") : tr("No"));
        button->setObjectName(yes ? QStringLiteral("yes") : QStringLiteral("no"));
        button->setAccessibleName(tr("%1: %2").arg(parameter.name, button->text()));
        button->setFocusPolicy(Qt::NoFocus);
        button->setChecked(yes == on);
        both->addButton(button);
        line->addWidget(button);
        if (yes != on) // the list is made again then, with the button in it
            connect(button, &QPushButton::clicked, this, [this, id = parameter.id] { emit switched(id); }, Qt::QueuedConnection);
    }
    line->addStretch(1);
    setItemWidget(row, VALUE, cell);
}

/** Adds a line below a row that says something about it. */
void ParametersTree::addNote(QTreeWidgetItem *heading, const QString &text, bool wrong) {
    auto *note = new QTreeWidgetItem(heading);
    note->setFlags(Qt::ItemIsEnabled | Qt::ItemNeverHasChildren);
    note->setText(NAME, text);
    note->setToolTip(NAME, text);
    note->setForeground(NAME, wrong ? wrongColour(palette()) : palette().color(QPalette::PlaceholderText));
    note->setFirstColumnSpanned(true);
}

/** Adds a value that only its source can change, with the way there. */
void ParametersTree::addOutside(QTreeWidgetItem *heading, const ParameterShown &value, const QString &part) {
    auto *row = new QTreeWidgetItem(heading);
    row->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemNeverHasChildren);
    const bool wrong = !value.result.reason.isEmpty();
    setTexts(row, value, {});
    const bool ofStock = isOfStock(value);
    const auto why = !ofStock         ? tr("Set in the printer profile %1").arg(value.source)
                     : part.isEmpty() ? tr("Set in the project stock %1").arg(value.source)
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
    showsWordsFrom(*from, WordsFrom::data);
    from->setAutoRaise(true);
    from->setText(from->fontMetrics().elidedText(source, Qt::ElideRight, scaled(118)));
    from->setEnabled(ofStock);
    from->setToolTip(source + QLatin1Char('\n') + (ofStock ? tr("Show this stock") : tr("Opening the printer profile from here comes in a later version")));
    connect(from, &QToolButton::clicked, this, [this, id = value.sourceId] { emit stockWanted(id); });
    from->setAccessibleDescription(from->toolTip());
    line->addWidget(result, 1);
    line->addWidget(from);
    setItemWidget(row, RESULT, cell);
}

/** The IDs of the chosen parameters, and of those under the chosen headings, in the order of the list. */
QStringList ParametersTree::chosen() const {
    QStringList ids;
    auto items = selectedItems();
    if (items.isEmpty() && currentItem())
        items = {currentItem()};
    for (const auto *item : std::as_const(items))
        forRowsIn(item, [&](const QTreeWidgetItem &row) {
            if (const auto id = row.data(NAME, PARAMETER).toString(); !id.isEmpty() && !ids.contains(id))
                ids << id;
        });
    return ids;
}

const ParameterShown *ParametersTree::parameter(const QString &id) const {
    const auto found = std::find_if(m_parameters.begin(), m_parameters.end(), [&](const auto &one) { return one.id == id; });
    return id.isEmpty() || found == m_parameters.end() ? nullptr : &*found;
}

/** The row that what can be done with one is about; null when several are chosen. */
QTreeWidgetItem *ParametersTree::onlyRow() const {
    const auto items = selectedItems();
    return items.size() == 1 ? items.first() : items.isEmpty() ? currentItem() : nullptr;
}

const ParameterShown *ParametersTree::onlyChosen() const {
    const auto *item = onlyRow();
    return item ? parameter(item->data(NAME, PARAMETER).toString()) : nullptr;
}

std::optional<ParameterPlace> ParametersTree::chosenGroup() const {
    const auto *item = onlyRow();
    if (!item || !item->data(NAME, PARAMETER).toString().isEmpty() || !item->data(NAME, READ_ONLY).toString().isEmpty())
        return std::nullopt;
    const auto place = placeOf(item);
    return item->data(NAME, KEY).toString() == place.scope + QLatin1Char('/') + place.group && !place.group.isEmpty() ? std::optional(place) : std::nullopt;
}

QString ParametersTree::whyNotOne() const {
    if (onlyChosen())
        return {};
    const auto *item = onlyRow();
    const auto why = item ? item->data(NAME, READ_ONLY).toString() : QString();
    return why.isEmpty() ? tr("Choose one value first") : why;
}

QTreeWidgetItem *ParametersTree::rowWith(int role, const QString &text) const {
    for (QTreeWidgetItemIterator it(const_cast<ParametersTree *>(this)); *it; ++it)
        if ((*it)->data(NAME, role).toString() == text)
            return *it;
    return nullptr;
}

QTreeWidgetItem *ParametersTree::rowOf(const QString &parameter) const { return rowWith(PARAMETER, parameter); }
QTreeWidgetItem *ParametersTree::rowOf(const ParameterPlace &group) const { return rowWith(KEY, group.scope + QLatin1Char('/') + group.group); }
QTreeWidgetItem *ParametersTree::emptyRow() const { return rowWith(KEY, EMPTY_ROW); }

/** Under which headings a row stands. */
ParameterPlace ParametersTree::placeOf(const QTreeWidgetItem *item) const {
    for (; item; item = item->parent())
        if (const auto *one = parameter(item->data(NAME, PARAMETER).toString()))
            return {one->scope, one->group};
        else if (const auto key = item->data(NAME, KEY).toString(); !key.isEmpty() && key != EMPTY_ROW) {
            if (!item->data(NAME, READ_ONLY).toString().isEmpty() || key.section(QLatin1Char('/'), 0, 0) == QLatin1StringView("library"))
                return {};
            return {key.section(QLatin1Char('/'), 0, 0), key.section(QLatin1Char('/'), 1)};
        }
    return {};
}

ParameterPlace ParametersTree::currentPlace() const {
    const auto *item = onlyRow();
    if (item && (!item->data(NAME, READ_ONLY).toString().isEmpty()))
        return {};
    return placeOf(item ? item : currentItem());
}

bool ParametersTree::chooseRow(QTreeWidgetItem *row) {
    if (!row)
        return false;
    for (auto *above = row->parent(); above; above = above->parent())
        above->setExpanded(true);
    setCurrentItem(row);
    scrollToItem(row);
    return true;
}
bool ParametersTree::choose(const QString &parameter) { return chooseRow(rowOf(parameter)); }

void ParametersTree::chooseFirst() {
    for (QTreeWidgetItemIterator it(this, QTreeWidgetItemIterator::NotHidden); *it; ++it)
        if (!(*it)->data(NAME, PARAMETER).toString().isEmpty()) {
            chooseRow(*it);
            return;
        }
}

bool ParametersTree::choose(const ParameterPlace &group) { return chooseRow(rowOf(group)); }

QString ParametersTree::neighbour(const QString &parameter, bool next) const {
    const auto *from = rowOf(parameter);
    for (auto *row = from ? (next ? itemBelow(from) : itemAbove(from)) : nullptr; row; row = next ? itemBelow(row) : itemAbove(row))
        if (const auto id = row->data(NAME, PARAMETER).toString(); !id.isEmpty())
            return id;
    return {};
}

void ParametersTree::keepEmptyRow(const std::optional<ParameterPlace> &place) {
    m_empty = place;
    showAll();
    if (auto *row = emptyRow())
        scrollToItem(row);
}

void ParametersTree::keepHeight(QTreeWidgetItem *row, int height) {
    const auto name = row ? nameOfRow(*row) : QString();
    if (name != m_tall)
        for (QTreeWidgetItemIterator it(this); *it && !m_tall.isEmpty(); ++it)
            if (nameOfRow(**it) == m_tall)
                (*it)->setSizeHint(VALUE, {});
    m_tall = name;
    m_height = height;
    if (row && row->sizeHint(VALUE) != QSize(0, height))
        row->setSizeHint(VALUE, {0, height});
}

void ParametersTree::keepGroups(const QList<ParameterPlace> &groups) {
    m_groups = groups;
    showAll();
}

void ParametersTree::find(const QString &text) {
    m_find = text.trimmed();
    filter();
    executeDelayedItemsLayout();
    emit laidOut();
}

/** Hides the rows that nobody looks for, and the headings with nothing left under them. */
void ParametersTree::filter() {
    const std::function<bool(QTreeWidgetItem *)> show = [&](QTreeWidgetItem *item) {
        if (item->data(NAME, KEY).toString().isEmpty() || item->data(NAME, KEY).toString() == EMPTY_ROW)
            return m_find.isEmpty() || item->data(NAME, KEY).toString() == EMPTY_ROW || item->text(NAME).contains(m_find, Qt::CaseInsensitive);
        bool any = m_find.isEmpty(), last = any;
        for (int i = 0; i < item->childCount(); ++i) {
            auto *child = item->child(i);
            const bool isNote = child->data(NAME, KEY).toString().isEmpty() && !(child->flags() & Qt::ItemIsSelectable);
            last = isNote ? last : show(child); // a note goes with the row above it
            child->setHidden(!last);
            any = any || last;
        }
        return any;
    };
    for (int i = 0; i < topLevelItemCount(); ++i)
        topLevelItem(i)->setHidden(!show(topLevelItem(i)));
}

bool ParametersTree::findsNothing() const {
    for (int i = 0; i < topLevelItemCount(); ++i)
        if (!topLevelItem(i)->isHidden())
            return false;
    return topLevelItemCount() > 0;
}

/** What stands directly under the heading of the project or a part: parameters in no group, and groups. */
QList<ParametersTree::Unit> ParametersTree::unitsIn(const QString &scope) const {
    QList<Unit> units;
    for (const auto &one : m_parameters)
        if (one.scope == scope && !one.exposed &&
            (one.group.isEmpty() || std::none_of(units.begin(), units.end(), [&](const Unit &unit) { return unit.group == one.group; })))
            units << Unit{one.group, one.id};
    return units;
}

QStringList ParametersTree::groupsIn(const QString &scope) const {
    QStringList names;
    for (const auto &unit : unitsIn(scope))
        if (!unit.group.isEmpty())
            names << unit.group;
    for (const auto &group : m_groups)
        if (group.scope == scope && !names.contains(group.group))
            names << group.group;
    return names;
}

std::optional<QString> ParametersTree::beforeAfterMoving(bool up) const {
    const auto group = chosenGroup();
    const auto *one = onlyChosen();
    if ((!group && !one) || (one && one->exposed))
        return std::nullopt;
    QStringList like; // the first parameter of each of its like
    qsizetype at = -1;
    if (one && !one->group.isEmpty()) {
        for (const auto &other : m_parameters)
            if (other.scope == one->scope && other.group == one->group && !other.exposed)
                like << other.id;
        at = like.indexOf(one->id);
    } else {
        for (const auto &unit : unitsIn(one ? one->scope : group->scope)) {
            if (one ? unit.first == one->id : unit.group == group->group)
                at = like.size();
            like << unit.first;
        }
    }
    if (at < 0 || (up ? at == 0 : at + 1 == like.size()))
        return std::nullopt;
    return up ? like[at - 1] : like.value(at + 2);
}

/** The parameter that follows another one, without some; empty for the last. */
QString ParametersTree::nextTo(const QString &parameter, const QStringList &without) const {
    const auto *from = this->parameter(parameter);
    bool after = false;
    for (const auto &one : m_parameters) {
        if (after && one.scope == from->scope && !without.contains(one.id))
            return one.id;
        after = after || one.id == parameter;
    }
    return {};
}

void ParametersTree::updateGeometries() {
    QTreeWidget::updateGeometries();
    emit laidOut();
}

void ParametersTree::scrollContentsBy(int dx, int dy) {
    QTreeWidget::scrollContentsBy(dx, dy);
    m_uses->stop();
    emit laidOut();
}

bool ParametersTree::viewportEvent(QEvent *event) {
    if (event->type() == QEvent::MouseMove) {
        const auto index = indexAt(static_cast<QMouseEvent *>(event)->position().toPoint());
        const auto *row = index.column() == USES ? itemFromIndex(index) : nullptr;
        const auto over = row ? row->data(NAME, PARAMETER).toString() : QString();
        if (over != m_hovered || over.isEmpty()) {
            m_uses->leave();
            m_hovered = over;
            if (!over.isEmpty()) {
                m_uses->stop(); // that of another row
                m_uses->begin();
            }
        }
    } else if (event->type() == QEvent::Leave) {
        m_uses->leave();
        m_hovered.clear();
    } else if (event->type() == QEvent::Resize) {
        const bool taken = QTreeWidget::viewportEvent(event);
        emit laidOut();
        return taken;
    }
    return QTreeWidget::viewportEvent(event);
}

/** Shows where the parameter under the pointer is used. */
void ParametersTree::showUses() {
    const auto *one = parameter(m_hovered);
    auto *row = one ? rowOf(one->id) : nullptr;
    if (!row)
        return;
    const auto cell = visualRect(indexFromItem(row, USES));
    m_uses->fill({}, {{one->name, one->uses}}, false);
    m_uses->showAt({viewport()->mapToGlobal(cell.topLeft()), cell.size()});
}

/** Asks for a field in a row, when there is something to type in it. */
void ParametersTree::doEdit(QTreeWidgetItem *row, int column) {
    if (!row)
        return;
    if (const auto id = row->data(NAME, PARAMETER).toString(); !id.isEmpty())
        emit editWanted(id, Column(column));
    else if (const auto group = placeOf(row); !group.group.isEmpty() && row == rowOf(group))
        emit renameWanted(group);
    else if (!row->data(NAME, KEY).toString().isEmpty() && row->childCount() > 0)
        row->setExpanded(!row->isExpanded());
}

bool ParametersTree::event(QEvent *event) {
    if (event->type() == QEvent::ShortcutOverride) // these are for the list before they are for the window
        switch (static_cast<QKeyEvent *>(event)->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_F2:
        case Qt::Key_Space: event->accept(); return true;
        default: break;
        }
    return QTreeWidget::event(event);
}

void ParametersTree::keyPressEvent(QKeyEvent *event) {
    const auto *one = onlyChosen();
    switch (event->key()) {
    case Qt::Key_F2: doEdit(onlyRow(), NAME); break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (chosenGroup())
            onlyRow()->setExpanded(!onlyRow()->isExpanded());
        else
            doEdit(onlyRow(), VALUE);
        break;
    case Qt::Key_Space:
        if (!one || !isSwitch(*one))
            return QTreeWidget::keyPressEvent(event);
        emit switched(one->id);
        break;
    default: return QTreeWidget::keyPressEvent(event);
    }
    event->accept();
}

QStringList ParametersTree::mimeTypes() const { return {DRAGGED}; }

/** What is dragged: whose list it is, whether it is a whole group, and the parameters. */
QMimeData *ParametersTree::mimeData(const QList<QTreeWidgetItem *> &) const {
    const auto ids = chosen();
    if (ids.isEmpty())
        return nullptr;
    auto *data = new QMimeData;
    data->setData(DRAGGED, (QStringList{m_token, chosenGroup() ? QStringLiteral("group") : QString()} + ids).join(QLatin1Char('\n')).toUtf8());
    return data;
}

void ParametersTree::dragMoveEvent(QDragMoveEvent *event) {
    QTreeWidget::dragMoveEvent(event);
    if (!event->mimeData()->data(DRAGGED).startsWith(m_token.toUtf8()))
        event->ignore(); // it is from the list of another window
}

void ParametersTree::dropEvent(QDropEvent *event) {
    auto ids = QString::fromUtf8(event->mimeData()->data(DRAGGED)).split(QLatin1Char('\n'));
    const auto token = ids.takeFirst();
    const bool isGroup = !ids.isEmpty() && !ids.takeFirst().isEmpty();
    auto *on = itemAt(event->position().toPoint());
    auto where = dropIndicatorPosition();
    stopAutoScroll();
    setState(NoState);
    viewport()->update();
    if (token != m_token || ids.isEmpty() || !on || !on->data(NAME, READ_ONLY).toString().isEmpty())
        return event->ignore();
    while (on->data(NAME, PARAMETER).toString().isEmpty() && on->data(NAME, KEY).toString().isEmpty() && itemAbove(on)) {
        on = itemAbove(on); // from a note to its row
        where = BelowItem;
    }
    const auto place = placeOf(on);
    const auto *target = parameter(on->data(NAME, PARAMETER).toString());
    if (target && target->exposed)
        return event->ignore();
    std::optional<QString> group = place.group;
    QString before;
    if (const bool isHeading = !target; isGroup && !place.group.isEmpty()) { // a group goes beside another one, not into it
        group.reset();
        const auto units = unitsIn(place.scope);
        qsizetype at = 0;
        while (at < units.size() && units[at].group != place.group)
            ++at;
        before = units.value(where == AboveItem && isHeading ? at : at + 1).first;
        if (ids.contains(before))
            return event->ignore(); // it is there
    } else if (target) {
        before = where == AboveItem ? target->id : nextTo(target->id, ids);
        if (isGroup)
            group.reset();
    } else {
        if (isGroup)
            group.reset();
        if (where == AboveItem && !place.group.isEmpty())
            group = QString();
        if (where != OnItem)
            for (const auto &one : std::as_const(m_parameters))
                if (one.scope == place.scope && (place.group.isEmpty() || one.group == place.group) && !ids.contains(one.id)) {
                    before = one.id;
                    break;
                }
    }
    if (ids.contains(before))
        return event->ignore();
    event->setDropAction(Qt::CopyAction); // else Qt takes the rows out of the list itself
    event->accept();
    QMetaObject::invokeMethod(this, [this, ids, place, group, before] { emit dropped(ids, place.scope, group, before); }, Qt::QueuedConnection);
}
