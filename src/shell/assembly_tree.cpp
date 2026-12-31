#include "assembly_tree.h"

#include "assembly_work.h"
#include "interface_scale.h"
#include "name_field.h"
#include "process_chips.h"
#include "process_picks.h"
#include "screen_part.h"

#include <QApplication>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QStyle>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

#include <algorithm>
#include <cstddef>
#include <vector>

using Qt::StringLiterals::operator""_s;

namespace {

/** What a row stands for: one path, or those of several placings of one part. */
constexpr int PATHS = Qt::UserRole;

QStringList pathsOf(const QTreeWidgetItem &row) { return row.data(0, PATHS).toStringList(); }
/** Under which name the row of several placings is remembered. */
QString keyOf(const QStringList &paths, const AssemblyList &list) {
    const auto *one = list.instance(paths.first());
    return AssemblyList::parentOf(paths.first()) + u'*' + (one ? one->source : QString());
}

} // namespace

AssemblyTree::AssemblyTree(AssemblyWork &work, QWidget *parent) : QWidget(parent), m_work(work), m_picks(new ProcessPicks), m_tree(new QTreeWidget), m_empty(new QLabel) {
    nameScreenPart(*this, QLatin1StringView("SCR-ASM-01.E2"), tr("Assembly tree"));
    m_empty->setText(tr("Nothing is placed yet · Choose Insert in the toolbar, or a part of the library."));
    m_empty->setObjectName(u"assembly-empty"_s);
    m_empty->setWordWrap(true);
    m_empty->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_empty->setMargin(scaled(8));
    m_tree->setObjectName(u"assembly-rows"_s);
    m_tree->setAccessibleName(tr("Parts of the assembly"));
    m_tree->setHeaderHidden(true);
    m_tree->setColumnCount(2);
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_tree->setExpandsOnDoubleClick(false); // it opens a sub-assembly in the view
    m_tree->setUniformRowHeights(true);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tree->installEventFilter(this);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_picks);
    layout->addWidget(m_empty);
    layout->addWidget(m_tree, 1);
    connect(m_picks, &ProcessPicks::changed, this, &AssemblyTree::list);
    connect(m_tree, &QTreeWidget::itemSelectionChanged, this, &AssemblyTree::takeChoice);
    connect(m_tree, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem *row) { unfold(*row, true); });
    connect(m_tree, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem *row) { unfold(*row, false); });
    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, [this](const QTreeWidgetItem *row) {
        const auto paths = pathsOf(*row);
        if (paths.size() == 1 && !m_work.list().groupAt(paths.first()).isEmpty())
            m_work.openGroup(paths.first());
        else if (paths.size() == 1)
            rename();
    });
    connect(m_tree, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint &at) {
        if (!m_tree->itemAt(at))
            return;
        auto *shown = menu();
        shown->setAttribute(Qt::WA_DeleteOnClose);
        shown->popup(m_tree->viewport()->mapToGlobal(at));
    });
    connect(&work, &AssemblyWork::listChanged, this, &AssemblyTree::list);
    connect(&work, &AssemblyWork::choiceChanged, this, &AssemblyTree::showChoice);
    connect(&work, &AssemblyWork::stateChanged, this, [this] {
        if (freeParts() != m_free)
            list();
    });
    list();
}

/** The paths of the parts that nothing positions, while that is shown (R-ASM-012). */
QStringList AssemblyTree::freeParts() const {
    QStringList paths;
    if (m_work.showsFirmness())
        for (const auto &state : m_work.placements().states)
            if (state.firmness == PlacementList::Firmness::Free)
                paths << AssemblyList::join(m_work.open(), state.instance);
    return paths;
}

void AssemblyTree::list() {
    m_isShowing = true;
    m_free = freeParts();
    if (m_field)
        m_field->cancel();
    m_tree->clear();
    const auto &assembly = m_work.list();
    QSet<QString> processes;
    int total = 0;
    QStringList groups{QString()}; // only what is placed: a sub-assembly can be in the project and nowhere in the assembly
    for (qsizetype i = 0; i < groups.size(); ++i)
        for (const auto *one : assembly.in(QString(groups[i]))) {
            const auto *source = assembly.source(one->source);
            if (one->isGroup() && !groups.contains(one->source))
                groups << one->source;
            else if (source && !source->process.isEmpty())
                processes << source->process;
            if (i == 0)
                total += one->isGroup() ? assembly.groups.value(one->source).parts : 1;
        }
    m_picks->setOffered(processes);
    m_matching.clear();
    m_picks->showCount(matching({}), total);
    fill(*m_tree->invisibleRootItem(), {});
    m_isShowing = false;
    const bool isEmpty = m_work.list().instances.isEmpty();
    m_empty->setVisible(isEmpty);
    m_tree->setVisible(!isEmpty);
    showChoice();
}

/** How many parts in a sub-assembly are listed, also those of the sub-assemblies in it. */
int AssemblyTree::matching(const QString &group) {
    if (const auto known = m_matching.constFind(group); known != m_matching.constEnd())
        return *known;
    const auto &list = m_work.list();
    int count = 0;
    for (const auto *one : list.in(group)) {
        const auto *source = list.source(one->source);
        count += one->isGroup() ? matching(one->source) : int(m_picks->lets(source ? source->process : QString()));
    }
    m_matching.insert(group, count);
    return count;
}

/** Lists what the sub-assembly at a path has in it, with the rows of what is unfolded. */
void AssemblyTree::fill(QTreeWidgetItem &over, const QString &path) {
    const auto &list = m_work.list();
    std::vector<QStringList> rows;
    QHash<QString, std::size_t> bySource;
    for (const auto *one : list.in(list.groupAt(path))) {
        const auto here = AssemblyList::join(path, one->id);
        const auto *source = list.source(one->source);
        if (m_picks->isOn() && !(one->isGroup() ? matching(one->source) > 0 : m_picks->lets(source ? source->process : QString())))
            continue;
        if (one->isGroup()) {
            rows.push_back({here});
        } else if (const auto found = bySource.constFind(one->source); found != bySource.constEnd()) {
            rows[*found] << here;
        } else {
            bySource.insert(one->source, rows.size());
            rows.push_back({here});
        }
    }
    for (const auto &paths : rows) {
        auto *row = new QTreeWidgetItem(&over);
        dress(*row, paths);
        if (paths.size() > 1) {
            for (const auto &one : paths)
                dress(*new QTreeWidgetItem(row), {one});
            row->setExpanded(m_spread.contains(keyOf(paths, list)));
        } else if (!list.groupAt(paths.first()).isEmpty()) {
            row->setChildIndicatorPolicy(QTreeWidgetItem::ShowIndicator);
            if (m_picks->isOn() || m_unfolded.contains(paths.first())) { // chips show where their parts are
                fill(*row, paths.first());
                row->setExpanded(true);
            }
        }
    }
}

/** The words and the look of a row. */
void AssemblyTree::dress(QTreeWidgetItem &row, const QStringList &paths) {
    const auto &list = m_work.list();
    const auto &one = *list.instance(paths.first());
    const auto *source = list.source(one.source);
    row.setData(0, PATHS, paths);
    if (one.isGroup()) {
        const int parts = list.groups.value(one.source).parts;
        const int listed = matching(one.source);
        const auto folded = parts == 1 ? tr("%1 · 1 part").arg(one.name) : tr("%1 · %2 parts").arg(one.name, QString::number(parts));
        const auto some = tr("%1 · %2 of %3 parts").arg(one.name, QString::number(listed), QString::number(parts));
        row.setText(0, m_picks->isOn() ? some : m_unfolded.contains(paths.first()) ? one.name : folded);
    } else {
        row.setText(0, paths.size() > 1 ? tr("%1 × %2", "the name of a part, and how many of it").arg(source ? source->name : one.name, QString::number(paths.size())) : one.name);
    }
    const auto free = std::ranges::count_if(paths, [this](const QString &path) { return m_free.contains(path); });
    if (free == paths.size())
        row.setText(0, tr("%1 · free", "the name of a part that nothing positions yet").arg(row.text(0)));
    else if (free > 0)
        row.setText(0, tr("%1 · %2 free", "the name of a part placed several times, and how many of them nothing positions yet").arg(row.text(0), QString::number(free)));
    if (source && !source->process.isEmpty()) {
        row.setIcon(1, processIcon(source->process, *this));
        row.setText(1, processWord(source->process));
        row.setForeground(1, processColour(source->process, palette()));
    }
    const bool isMissing = std::ranges::any_of(paths, [&](const QString &path) { return !list.instance(path)->missing.isEmpty(); });
    const bool isHidden = std::ranges::all_of(paths, [&](const QString &path) { return list.instance(path)->hidden; });
    QStringList notes;
    if (isMissing) {
        row.setIcon(0, style()->standardIcon(QStyle::SP_MessageBoxWarning));
        notes << one.missing;
    }
    if (isHidden)
        notes << tr("Hidden");
    if (one.mode == u"reference"_s)
        notes << tr("Reference: not in parts lists and exports");
    if (isHidden || isMissing)
        row.setForeground(0, palette().color(QPalette::Disabled, QPalette::Text));
    if (!notes.isEmpty()) {
        row.setToolTip(0, notes.join(u'\n'));
        row.setData(0, Qt::AccessibleDescriptionRole, notes.join(u". "_s));
    }
}

QTreeWidgetItem *AssemblyTree::rowOf(const QString &path) const {
    QTreeWidgetItem *several = nullptr;
    for (QTreeWidgetItemIterator row(m_tree); *row; ++row) {
        const auto paths = pathsOf(**row);
        if (paths.contains(path)) {
            if (paths.size() == 1)
                return *row;
            several = *row;
        }
    }
    return several;
}

/** Shows what is chosen, and the rows of the sub-assembly that is open. */
void AssemblyTree::showChoice() {
    for (auto open = m_work.open(); !open.isEmpty(); open = AssemblyList::parentOf(open))
        if (!m_unfolded.contains(open)) {
            for (; !open.isEmpty(); open = AssemblyList::parentOf(open))
                m_unfolded << open;
            m_work.setUnfolded(m_unfolded);
            return list(); // which comes here again
        }
    m_isShowing = true;
    const QSet<QString> chosen(m_work.chosen().begin(), m_work.chosen().end());
    QTreeWidgetItem *first = nullptr;
    for (QTreeWidgetItemIterator at(m_tree); *at; ++at) {
        auto &row = **at;
        const auto paths = pathsOf(row);
        const auto among = std::ranges::count_if(paths, [&](const QString &path) { return chosen.contains(path); });
        const bool isWhole = among == paths.size();
        const bool isInRow = row.parent() && pathsOf(*row.parent()).size() > 1; // of several placings
        if (among && !isWhole)
            row.setExpanded(true); // only some of them: their own rows show which
        row.setSelected(isWhole && !(isInRow && row.parent()->isSelected()));
        auto font = row.font(0);
        font.setBold(paths.first() == m_work.open());
        row.setFont(0, font);
        if (row.isSelected() && !first)
            first = &row;
    }
    if (first)
        m_tree->scrollToItem(first);
    m_isShowing = false;
}

void AssemblyTree::takeChoice() {
    if (m_isShowing)
        return;
    QStringList paths;
    if (m_picks->isOn() && QApplication::keyboardModifiers() & (Qt::ControlModifier | Qt::ShiftModifier))
        for (const auto &path : m_work.chosen())
            if (!rowOf(path))
                paths << path; // it is only not listed
    for (const auto *row : m_tree->selectedItems())
        for (const auto &path : pathsOf(*row))
            if (!paths.contains(path))
                paths << path;
    m_work.choose(paths);
}

void AssemblyTree::unfold(QTreeWidgetItem &row, bool isOpen) {
    if (m_isShowing)
        return;
    const auto paths = pathsOf(row);
    if (paths.size() > 1) {
        const auto key = keyOf(paths, m_work.list());
        if (isOpen)
            m_spread << key;
        else
            m_spread.remove(key);
        return;
    }
    if (m_picks->isOn()) // only here: the view goes on as it was
        return;
    const auto path = paths.first();
    if (isOpen) {
        m_unfolded << path;
    } else {
        m_unfolded.removeIf([&](const QString &one) { return one == path || one.startsWith(path + u'/'); });
        if (AssemblyList::unitIn(m_work.open(), path).size() || m_work.open() == path) {
            m_work.openGroup(AssemblyList::parentOf(path)); // what is folded cannot stay open
        }
    }
    m_work.setUnfolded(m_unfolded);
    QMetaObject::invokeMethod(this, &AssemblyTree::list, Qt::QueuedConnection); // the tree still works with the row
}

bool AssemblyTree::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_tree && event->type() == QEvent::KeyPress) {
        const auto &key = static_cast<QKeyEvent &>(*event);
        switch (key.key()) {
        case Qt::Key_Delete:
        case Qt::Key_Backspace: m_work.remove(); return true;
        case Qt::Key_F2: rename(); return true;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (m_work.choseGroup())
                m_work.openGroup(m_work.chosen().first());
            else
                rename();
            return true;
        default: break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void AssemblyTree::rename() {
    if (m_work.chosen().size() != 1)
        return;
    const auto path = m_work.chosen().first();
    const auto *one = m_work.list().instance(path);
    auto *row = rowOf(path);
    if (!one || !row)
        return;
    if (row->parent() && !row->parent()->isExpanded())
        row->parent()->setExpanded(true);
    m_tree->scrollToItem(row);
    m_field = new NameField(one->name, m_tree->visualItemRect(row), [this, id = one->id](const QString &name) {
        QString why;
        const auto told = connect(&m_work, &AssemblyWork::said, this, [&why](const QString &reason) { why = reason; });
        const bool isDone = m_work.run(u"set_instance"_s, {{u"instance"_s, id}, {u"name"_s, name}});
        disconnect(told);
        return isDone ? QString() : why;
    }, m_tree->viewport());
    connect(m_field, &NameField::closed, m_tree, [this] { m_tree->setFocus(Qt::OtherFocusReason); });
}

/** Puts the chosen ones into another sub-assembly, where they keep their place in the project. */
void AssemblyTree::moveInto(const QString &into) {
    QJsonArray ids;
    QStringList then;
    for (const auto &path : m_work.chosen()) {
        ids << AssemblyList::lastOf(path);
        then << AssemblyList::join(into, AssemblyList::lastOf(path));
    }
    QJsonObject args{{u"instances"_s, ids}};
    if (const auto from = m_work.place(); !from.isEmpty())
        args.insert(u"from"_s, from);
    if (!into.isEmpty())
        args.insert(u"into"_s, into);
    if (!m_work.run(u"regroup_instances"_s, args))
        return;
    m_work.openGroup(into);
    m_work.choose(then);
}

void AssemblyTree::addMoves(QMenu &menu) {
    const auto place = m_work.place();
    const auto &list = m_work.list();
    auto *into = menu.addMenu(tr("Move into"));
    into->setObjectName(u"assembly-move-into"_s);
    for (const auto *one : list.in(list.groupAt(place)))
        if (const auto path = AssemblyList::join(place, one->id); one->isGroup() && !m_work.chosen().contains(path))
            into->addAction(QString(one->name).replace(u'&', u"&&"_s), this, [this, path] { moveInto(path); });
    into->setEnabled(!into->isEmpty());
    auto *out = menu.addAction(tr("Take out of the sub-assembly"), this, [this, place] { moveInto(AssemblyList::parentOf(place)); });
    out->setObjectName(u"assembly-take-out"_s);
    out->setEnabled(!place.isEmpty());
}

QMenu *AssemblyTree::menu() {
    auto *menu = new QMenu(this);
    const auto &chosen = m_work.chosen();
    if (chosen.isEmpty())
        return menu;
    if (m_work.choseGroup()) {
        menu->addAction(tr("Open"), this, [this] { m_work.openGroup(m_work.chosen().value(0)); })->setObjectName(u"assembly-row-open"_s);
        menu->addAction(tr("Dissolve"), &m_work, &AssemblyWork::dissolve)->setObjectName(u"assembly-row-dissolve"_s);
        menu->addSeparator();
    }
    auto *name = menu->addAction(tr("Rename"), this, &AssemblyTree::rename);
    name->setObjectName(u"assembly-rename"_s);
    name->setEnabled(chosen.size() == 1);
    const bool isHidden = std::ranges::all_of(chosen, [this](const QString &path) { return m_work.list().instance(path)->hidden; });
    menu->addAction(isHidden ? tr("Show") : tr("Hide"), &m_work, [this, isHidden] { m_work.hide(!isHidden); })->setObjectName(u"assembly-hide"_s);
    menu->addAction(tr("New sub-assembly of these"), &m_work, &AssemblyWork::group)->setObjectName(u"assembly-row-group"_s);
    addMoves(*menu);
    if (chosen.size() == 1 && m_more)
        m_more(*menu, chosen.first());
    menu->addSeparator();
    menu->addAction(tr("Delete"), &m_work, &AssemblyWork::remove)->setObjectName(u"assembly-delete"_s);
    return menu;
}
