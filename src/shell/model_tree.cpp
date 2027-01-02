#include "model_tree.h"

#include "body_processes.h"
#include "enclosure_panel.h"
#include "interface_scale.h"
#include "link_chip.h"
#include "lock.h"
#include "model_tree_rows.h"
#include "name_field.h"
#include "process_chips.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "sketch_links.h"
#include "sketch_shelf.h"

#include <QAction>
#include <QEvent>
#include <QHeaderView>
#include <QIcon>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QScopedValueRollback>
#include <QScrollBar>
#include <QSet>
#include <QSignalBlocker>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

using namespace tree_rows;

namespace {

/** The whole body that a feature made. */
render::Item bodyOf(const QString &feature) { return {feature.toStdString(), render::Kind::body, 0}; }

/** Whether a row is the circuit, one of its parts or one of its boards, which are no parts of the model. */
bool isBoardRow(const QTreeWidgetItem &row) {
    const auto type = row.data(0, TYPE).toString();
    return type == NETLIST || type == LAYOUT || type == CIRCUIT_PART || type == CIRCUIT_CABLE;
}

/** A text for a place that is empty. */
QLabel *emptyText(const QString &text) {
    auto *label = new QLabel(text);
    label->setWordWrap(true);
    label->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    setScaledMargins(*label, 8);
    label->setForegroundRole(QPalette::PlaceholderText);
    label->setBackgroundRole(QPalette::Base);
    label->setAutoFillBackground(true);
    return label;
}

} // namespace

ModelTree::ModelTree(Project &project, Selection &selection, QWidget *parent)
    : QTabWidget(parent), m_project(project), m_selection(selection), m_processes(new BodyProcesses(project, selection, *this)), m_links(new SketchLinks(project, selection, this)),
      m_filter(new ProcessFilter(*m_processes)), m_tree(new QTreeWidget), m_empty(emptyText(tr("No parts yet · Press S and click a plane to start one"))),
      m_sketches(new QTreeWidget), m_noSketches(emptyText(tr("No sketches yet"))) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E5"), tr("Model tree"));
    m_tree->setObjectName(QStringLiteral("parts"));
    m_tree->setAccessibleName(tr("Parts"));
    m_tree->setColumnCount(3);
    m_tree->setHeaderHidden(true);
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tree->header()->setSectionResizeMode(CHIP, QHeaderView::ResizeToContents); // no width while no row has a chip
    m_tree->header()->setSectionResizeMode(PROCESS, QHeaderView::ResizeToContents);
    m_tree->header()->setMinimumSectionSize(0);
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_tree->setFrameShape(QFrame::NoFrame);
    m_empty->setObjectName(QStringLiteral("noParts"));
    auto *parts = new QWidget;
    auto *layout = new QVBoxLayout(parts);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_filter);
    layout->addWidget(m_tree);
    layout->addWidget(m_empty);
    addTab(parts, tr("Parts"));
    m_sketches->setObjectName(QStringLiteral("sketches"));
    m_sketches->setAccessibleName(tr("Sketches"));
    m_sketches->setHeaderHidden(true);
    m_sketches->setRootIsDecorated(false);
    m_sketches->setFrameShape(QFrame::NoFrame);
    m_sketches->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_shelf = new SketchShelf(project, *m_sketches, *m_noSketches); // SCR-SKETCH-06
    addTab(m_shelf, tr("Sketches"));
    whenScaled(*m_tree, [this] { m_tree->setIconSize(scaled(QSize(14, 14))); });
    m_tree->setExpandsOnDoubleClick(false); // only the arrow opens and closes a part (R-APP-028 C3)
    for (auto *list : {m_tree, m_sketches}) {
        // A double-click on a name renames it (C1, C2); Enter and the menu open a sketch (C9).
        connect(list, &QTreeWidget::itemDoubleClicked, this,
                [this](const QTreeWidgetItem *row) {
                    if (isBoardRow(*row)) {
                        openRow(row);
                        return;
                    }
                    QTimer::singleShot(0, this, [this, id = row->data(0, FEATURE).toString()] { rename(id); });
                });
        list->installEventFilter(this);
        list->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(list, &QWidget::customContextMenuRequested, this, [this, list](const QPoint &at) {
            if (const auto *row = list->itemAt(at)) {
                const std::unique_ptr<QMenu> menu(rowMenu(row->data(0, FEATURE).toString()));
                menu->exec(list->viewport()->mapToGlobal(at));
            }
        });
        connect(list->verticalScrollBar(), &QScrollBar::valueChanged, this, &ModelTree::placeField);
    }
    connect(m_filter, &ProcessFilter::changed, this, &ModelTree::filterRows);
    connect(&project, &Project::changed, this, &ModelTree::showParts);
    connect(&selection, &Selection::changed, this, [this] {
        if (!m_showing && !m_chosenPart.isEmpty()) { // chosen elsewhere: no longer the part of the tree
            m_chosenPart.clear();
            emit chosenChanged();
        }
        if (!m_showing && !m_litParts.isEmpty() && !m_selection.items().empty())
            emit circuitPartChosen({});
        showSelection();
    });
    connect(m_tree, &QTreeWidget::itemSelectionChanged, this, [this] { select(*m_tree); });
    connect(m_sketches, &QTreeWidget::itemSelectionChanged, this, [this] { select(*m_sketches); });
    for (auto *list : {m_tree, m_sketches})
        list->viewport()->installEventFilter(this); // Shift+click adds a row, or takes it out (R-SKT-047 C1)
    showParts();
}

/** Lists the parts again, with those closed that were. */
void ModelTree::showParts() {
    QSet<QString> closed;
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i)
        if (const auto *part = m_tree->topLevelItem(i); !part->isExpanded() && part->childCount() > 0)
            closed << part->data(0, FEATURE).toString();
    const auto current = m_tree->currentItem() ? m_tree->currentItem()->data(0, FEATURE).toString() : QString();
    {
        const QScopedValueRollback showing(m_showing, true);
        m_tree->clear();
        m_rows.clear();
        for (const auto &part : m_project.parts()) {
            auto *row = new QTreeWidgetItem(m_tree, {part.name});
            row->setData(0, FEATURE, part.id);
            row->setData(0, PART, part.id);
            if (part.id == current)
                m_tree->setCurrentItem(row, 0, QItemSelectionModel::NoUpdate);
            for (const auto &feature : part.features) {
                auto *step = new QTreeWidgetItem(row, {feature.name});
                step->setData(0, FEATURE, feature.id);
                step->setData(0, TYPE, feature.type);
                step->setData(0, PART, part.id);
                step->setData(0, NAME, feature.name);
                m_rows[feature.id] = step;
                if (feature.id == current)
                    m_tree->setCurrentItem(step, 0, QItemSelectionModel::NoUpdate);
            }
            row->setExpanded(!closed.contains(part.id));
        }
        addBoards(closed);
    }
    m_tree->setVisible(m_tree->topLevelItemCount() > 0);
    m_empty->setVisible(m_tree->topLevelItemCount() == 0);
    showSketches();
    filterRows();
    showSelection();
    placeField();
}

void ModelTree::showBoards(const QList<Board> &boards, const QStringList &parts, const QList<Cable> &cables, const QString &circuit) {
    if (boards == m_boards && cables == m_cables && parts == m_circuitParts && circuit == m_circuit)
        return;
    m_circuitParts = parts;
    m_boards = boards;
    m_cables = cables;
    m_circuit = circuit;
    showParts();
}

void ModelTree::showCircuitMark(const QStringList &parts) {
    if (parts == m_litParts)
        return;
    m_litParts = parts;
    showSelection();
}

/** Adds the rows of the circuit, its parts and its boards. They are no parts of the model, so that nothing is selected by them. */
void ModelTree::addBoards(const QSet<QString> &closed) {
    if (m_boards.isEmpty() && m_circuitParts.isEmpty())
        return;
    auto *netlist = new QTreeWidgetItem(m_tree, {tr("Netlist")});
    netlist->setData(0, TYPE, NETLIST);
    netlist->setData(0, FEATURE, NETLIST); // by which it stays closed
    netlist->setData(0, NAME, m_circuit);
    for (const auto &part : std::as_const(m_circuitParts)) {
        auto *row = new QTreeWidgetItem(netlist, {part});
        row->setData(0, TYPE, CIRCUIT_PART);
        row->setData(0, NAME, part);
    }
    for (const auto &cable : std::as_const(m_cables)) { // trace: R-ELEC-037.C5
        auto *row = new QTreeWidgetItem(netlist, {cable.name});
        row->setData(0, TYPE, CIRCUIT_CABLE);
        if (cable.isInChain)
            (new QTreeWidgetItem(row, {tr("Cable chain")}))->setData(0, TYPE, CIRCUIT_CABLE);
        row->setExpanded(true);
    }
    netlist->setExpanded(!closed.contains(NETLIST));
    for (const auto &board : std::as_const(m_boards)) {
        auto *row = new QTreeWidgetItem(m_tree, {board.name});
        row->setData(0, TYPE, LAYOUT);
        row->setData(0, FEATURE, board.id);
        if (!board.linked.isEmpty()) { // trace: SCR-ELEC-04.E1, R-ELEC-020.C9
            auto *chip = new LinkChip; // on a row of its own, as it is longer than the names have room for
            chip->showTip(board.linked);
            auto *linked = new QTreeWidgetItem(row);
            linked->setData(0, TYPE, LAYOUT);
            linked->setData(0, FEATURE, board.id);
            linked->setData(0, Qt::AccessibleTextRole, chip->text());
            m_tree->setItemWidget(linked, 0, chip);
        } else if (board.isMilled) { // trace: R-ELEC-017.C1; a click is for the row, as a board is always milled
            auto *chip = new ProcessChip;
            chip->showProcess(board.id, QStringLiteral("cnc"));
            chip->setFocusPolicy(Qt::NoFocus);
            chip->setAttribute(Qt::WA_TransparentForMouseEvents);
            row->setToolTip(PROCESS, processLine(QStringLiteral("cnc")));
            m_tree->setItemWidget(row, PROCESS, chip);
        }
        for (const auto &jumper : board.jumpers) { // trace: R-ELEC-018.C5
            auto *pads = new QTreeWidgetItem(row, {(jumper.startsWith(u'J') ? tr("%1 jumper") : tr("%1 0 Ω resistor")).arg(jumper)});
            pads->setData(0, TYPE, LAYOUT);
            pads->setData(0, FEATURE, board.id);
        }
        if (board.wires > 0) { // which opens the board too
            auto *wires = new QTreeWidgetItem(row, {tr("Wires × %1").arg(board.wires)});
            wires->setData(0, TYPE, LAYOUT);
            wires->setData(0, FEATURE, board.id);
        }
    }
}

/** Lists only the bodies of the process that the filter names, with the parts that they are in (SCR-WOOD-09 E3). */
void ModelTree::filterRows() {
    const auto &wanted = m_filter->chosen();
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto *part = m_tree->topLevelItem(i);
        bool isListed = wanted.isEmpty(); // boards have no process
        for (int k = 0; k < part->childCount(); ++k) {
            const auto *body = m_processes->find(part->child(k)->data(0, FEATURE).toString());
            const bool isWanted = wanted.isEmpty() || (body && body->process == wanted);
            part->child(k)->setHidden(!isWanted);
            isListed = isListed || isWanted;
        }
        part->setHidden(!isListed);
    }
}

/** Lists the sketches of all parts, and marks the open one in both lists. */
void ModelTree::showSketches() {
    const auto mark = [this](QTreeWidgetItem *row, const QString &id, const QString &name) {
        const bool open = !m_open.isEmpty() && id == m_open;
        auto letters = font();
        letters.setBold(open);
        row->setFont(0, letters);
        row->setText(0, open ? tr("%1 (open)").arg(name) : name);
    };
    const auto current = m_sketches->currentItem() ? m_sketches->currentItem()->data(0, FEATURE).toString() : QString();
    {
        const QScopedValueRollback showing(m_showing, true);
        m_sketches->clear();
        m_cards.clear();
    }
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features) {
            if (feature.type != QLatin1String("sketch"))
                continue;
            if (auto *step = m_rows.value(feature.id))
                mark(step, feature.id, feature.name);
            auto *row = new QTreeWidgetItem(m_sketches);
            row->setData(0, FEATURE, feature.id);
            row->setData(0, TYPE, feature.type);
            row->setData(0, PART, part.id);
            m_cards[feature.id] = row;
            row->setToolTip(0, tr("%1 in %2").arg(feature.name, part.name));
            mark(row, feature.id, feature.name);
            if (feature.id == current) // only the current row: selecting it would select that sketch in the model (#256)
                m_sketches->setCurrentItem(row, 0, QItemSelectionModel::NoUpdate);
        }
    showSelection();
    m_shelf->refresh();
    markRows();
}

void ModelTree::showMarks(const StepMarks &marks) {
    m_marks = marks;
    markRows();
}

void ModelTree::showReferences(const QHash<QString, Reference> &references) {
    if (references == m_references)
        return;
    m_references = references;
    markRows();
}

void ModelTree::changeEvent(QEvent *event) {
    QTabWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange && m_tree)
        markRows(); // a row keeps the colour that it was given
}

/** Gives the rows of the marked steps and parts an icon, and says why in the tooltip. */
void ModelTree::markRows() {
    const auto show = [this](QTreeWidgetItem *row) {
        const auto mark = m_marks.constFind(row->data(0, FEATURE).toString());
        const bool isMarked = mark != m_marks.constEnd();
        row->setIcon(0, isMarked ? markIcon(mark->kind) : QIcon());
        row->setToolTip(0, isMarked ? mark->text : QString());
        row->setData(0, Qt::AccessibleDescriptionRole, isMarked ? mark->text : QString());
        const bool isOut = isMarked && (mark->kind == StepMark::Kind::NotBuilt || mark->kind == StepMark::Kind::Suppressed ||
                                          mark->kind == StepMark::Kind::Off); // grey, in its place (R-PRM-013 C4)
        row->setData(0, Qt::ForegroundRole, isOut ? QVariant(m_tree->palette().placeholderText()) : QVariant());
        auto letters = row->font(0);
        letters.setStrikeOut(isMarked && mark->kind == StepMark::Kind::Suppressed);
        row->setFont(0, letters);
    };
    const auto lock = lockIcon(*m_tree);
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto *part = m_tree->topLevelItem(i);
        if (isBoardRow(*part)) {
            part->setToolTip(0, part->data(0, NAME).toString());
            continue;
        }
        show(part);
        for (int k = 0; k < part->childCount(); ++k) {
            show(part->child(k));
            markReference(*part->child(k), lock);
            markInserted(*part->child(k));
            markProcess(*part->child(k), lock);
        }
    }
}

/** Puts the process of a body into a chip at the end of its row, and a padlock before one that a member made a reference (E1, S1). */
void ModelTree::markProcess(QTreeWidgetItem &row, const QIcon &lock) {
    const auto id = row.data(0, FEATURE).toString();
    const auto *body = m_processes->find(id);
    auto *chip = qobject_cast<ProcessChip *>(m_tree->itemWidget(&row, PROCESS));
    if (!body) {
        if (chip)
            m_tree->removeItemWidget(&row, PROCESS);
        return;
    }
    if (!chip) {
        chip = new ProcessChip;
        chip->setFocusPolicy(Qt::NoFocus); // the keys stay with the rows, whose menu has the same entries
        connect(chip, &ProcessChip::clicked, this, [this, chip] { m_processes->openMenu(*chip); });
        m_tree->setItemWidget(&row, PROCESS, chip);
    }
    if (chip->process() != body->process)
        chip->showProcess(id, body->process);
    if (!m_processes->isChosenReference(id) || m_marks.contains(id))
        return;
    row.setIcon(0, lock);
    row.setToolTip(0, processLine(body->process));
    row.setData(0, Qt::AccessibleDescriptionRole, processLine(body->process));
}

/** Gives the row of a reference a padlock, unless a mark says something more urgent there, and greys it while it is hidden. */
void ModelTree::markReference(QTreeWidgetItem &row, const QIcon &lock) {
    const auto id = row.data(0, FEATURE).toString();
    const auto reference = m_references.constFind(id);
    if (reference == m_references.constEnd())
        return;
    if (reference->isHidden)
        row.setData(0, Qt::ForegroundRole, m_tree->palette().placeholderText());
    if (m_marks.contains(id))
        return;
    row.setIcon(0, lock);
    const auto text = reference->isHidden ? tr("Hidden reference from %1").arg(reference->file)
                                          : tr("Reference from %1: it can be moved and hidden, not changed").arg(reference->file);
    row.setToolTip(0, text.toHtmlEscaped()); // or a file named "<b>" would be a format
    row.setData(0, Qt::AccessibleDescriptionRole, text);
}

void ModelTree::showInserted(const QHash<QString, Inserted> &inserted) {
    if (inserted == m_inserted)
        return;
    m_inserted = inserted;
    markRows();
}

void ModelTree::showOpen(const QString &sketch) {
    if (sketch == m_open)
        return;
    m_open = sketch;
    m_shelf->setSketchOpen(sketch);
    showSketches();
}

void ModelTree::openRow(const QTreeWidgetItem *row) {
    if (row->data(0, TYPE).toString() == LAYOUT)
        QTimer::singleShot(0, this, [this, id = row->data(0, FEATURE).toString()] { emit boardWanted(id); });
    if (row->data(0, TYPE).toString() == NETLIST)
        QTimer::singleShot(0, this, &ModelTree::schematicWanted);
    if (row->data(0, TYPE).toString() == QLatin1String("sketch"))
        QTimer::singleShot(0, this, [this, id = row->data(0, FEATURE).toString()] { emit openWanted(id); }); // not while the list works with the row
}

/** Marks the features of which something is selected. */
void ModelTree::showSelection() {
    if (m_showing)
        return;
    const QScopedValueRollback showing(m_showing, true);
    m_tree->clearSelection();
    m_sketches->clearSelection();
    for (const auto &item : m_selection.items()) {
        if (auto *row = m_rows.value(QString::fromStdString(item.body))) {
            row->setSelected(true);
            m_tree->scrollToItem(row);
        }
        if (auto *card = m_cards.value(QString::fromStdString(item.body)); card && item.kind == render::Kind::body) {
            card->setSelected(true);
            m_sketches->scrollToItem(card);
        }
    }
    for (int i = 0; i < m_tree->topLevelItemCount() && !m_litParts.isEmpty(); ++i)
        for (int k = 0; k < m_tree->topLevelItem(i)->childCount(); ++k)
            if (auto *row = m_tree->topLevelItem(i)->child(k); row->data(0, TYPE).toString() == CIRCUIT_PART && m_litParts.contains(row->data(0, NAME).toString())) {
                row->setSelected(true);
                m_tree->scrollToItem(row);
            }
}

bool ModelTree::eventFilter(QObject *watched, QEvent *event) {
    for (auto *list : {m_tree, m_sketches})
        if (watched == list && event->type() == QEvent::KeyPress && keyOfList(*list, static_cast<const QKeyEvent &>(*event)))
            return true;
    if (event->type() != QEvent::MouseButtonPress && event->type() != QEvent::MouseButtonDblClick)
        return QTabWidget::eventFilter(watched, event);
    const auto &press = static_cast<const QMouseEvent &>(*event);
    if (press.button() != Qt::LeftButton || press.modifiers() != Qt::ShiftModifier)
        return QTabWidget::eventFilter(watched, event);
    for (auto *list : {m_tree, m_sketches})
        if (watched == list->viewport())
            if (auto *row = list->itemAt(press.position().toPoint())) {
                row->setSelected(!row->isSelected()); // which selects it everywhere, through select()
                list->setCurrentItem(row, 0, QItemSelectionModel::NoUpdate);
                return true;
            }
    return QTabWidget::eventFilter(watched, event);
}

void ModelTree::choosePart(const QString &part) {
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i)
        if (auto *row = m_tree->topLevelItem(i); row->data(0, FEATURE).toString() == part) {
            m_tree->clearSelection();
            row->setSelected(true); // which selects it everywhere, through select()
            m_tree->setCurrentItem(row, 0, QItemSelectionModel::NoUpdate);
            return;
        }
}

/** Selects the bodies of the marked rows of a list; those of all its features for a part. */
void ModelTree::select(const QTreeWidget &list) {
    if (m_showing)
        return;
    if (const auto marked = list.selectedItems(); std::ranges::any_of(marked, [](const auto *row) { return isBoardRow(*row); })) {
        if (marked.size() == 1 && marked.front()->data(0, TYPE).toString() == CIRCUIT_PART)
            emit circuitPartChosen(marked.front()->data(0, NAME).toString());
        return; // the selection is one of the model
    }
    if (!m_litParts.isEmpty())
        emit circuitPartChosen({}); // something of the model instead
    const auto rows = list.selectedItems(); // before showSelection() marks the steps of a part too
    const auto chosen = &list == m_tree && rows.size() == 1 && !rows.front()->parent() ? rows.front()->data(0, FEATURE).toString() : QString();
    std::vector<render::Item> items;
    const auto take = [&](const QTreeWidgetItem *row) {
        const auto item = bodyOf(row->data(0, FEATURE).toString());
        if (std::find(items.begin(), items.end(), item) == items.end())
            items.push_back(item);
    };
    {
        const QScopedValueRollback showing(m_showing, true);
        for (const auto *row : list.selectedItems()) {
            emit partChosen(row->data(0, PART).toString());
            if (row->parent() || &list == m_sketches)
                take(row);
            for (int i = 0; i < row->childCount(); ++i)
                take(row->child(i));
        }
        m_selection.set(std::move(items));
    }
    showSelection(); // in the other list too
    if (chosen != m_chosenPart) {
        m_chosenPart = chosen;
        emit chosenChanged();
    }
    QStringList steps;
    const bool part = &list == m_tree && std::ranges::any_of(rows, [](const QTreeWidgetItem *row) { return !row->parent(); });
    for (const auto *row : rows)
        steps << row->data(0, FEATURE).toString();
    if (!rows.isEmpty())
        emit stepsChosen(rows.front()->data(0, PART).toString(), part ? QStringList() : steps);
}

/** Enter opens the sketch of the current row (C9); F2 renames the row (C1). True when the key did that. */
bool ModelTree::keyOfList(QTreeWidget &list, const QKeyEvent &key) {
    const auto *row = list.currentItem();
    if (!row || (key.modifiers() & ~Qt::KeypadModifier).toInt() != 0)
        return false;
    if (key.key() == Qt::Key_Return || key.key() == Qt::Key_Enter) {
        openRow(row);
        const auto type = row->data(0, TYPE).toString();
        return type == QLatin1String("sketch") || type == LAYOUT || type == NETLIST;
    }
    if (key.key() == Qt::Key_F2) {
        rename(row->data(0, FEATURE).toString());
        return true;
    }
    return false;
}

/** The row of a part, step or sketch in the list that is shown; in the other list when that one has none (a part). */
QTreeWidgetItem *ModelTree::rowOf(const QString &id) const {
    if (auto *card = m_cards.value(id); card && currentWidget() && currentWidget()->isAncestorOf(m_sketches))
        return card;
    if (auto *step = m_rows.value(id))
        return step;
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i)
        if (auto *part = m_tree->topLevelItem(i); part->data(0, FEATURE).toString() == id)
            return part;
    return nullptr;
}

void ModelTree::rename(const QString &id) {
    auto *row = rowOf(id);
    if (!row || isBoardRow(*row))
        return;
    if (m_field)
        m_field->cancel();
    auto *list = row->treeWidget();
    list->scrollToItem(row);
    const auto name = row->data(0, TYPE).isNull() ? row->text(0) : [&] {
        for (const auto &part : m_project.parts())
            for (const auto &feature : part.features)
                if (feature.id == id)
                    return feature.name; // without "(open)"
        return row->text(0);
    }();
    m_renaming = id;
    m_field = new NameField(name, list->visualItemRect(row), [this, id](const QString &newName) { return renameIn(m_project, id, newName); }, list->viewport());
    connect(m_field, &NameField::closed, this, [this, list] {
        m_renaming.clear();
        if (list->isVisible())
            list->setFocus(Qt::OtherFocusReason);
    });
}

/** Keeps the name field over its row when the rows are listed again or scroll; closes it when the row went. */
void ModelTree::placeField() {
    if (!m_field)
        return;
    if (const auto *row = rowOf(m_renaming))
        m_field->place(row->treeWidget()->visualItemRect(row));
    else
        m_field->cancel();
}

/** Asks for the tags of a sketch, separated by commas, which the filter of the Sketches tab offers (R-SKT-038 C4). */
void ModelTree::askTags(const QString &sketch) {
    bool given = false;
    const auto text = QInputDialog::getText(this, tr("Tags"), tr("Tags, separated by commas, such as openings, screws:"), QLineEdit::Normal,
                                            m_shelf->tagsOf(sketch).join(QStringLiteral(", ")), &given);
    if (!given)
        return;
    QJsonArray tags;
    for (const auto &tag : text.split(QLatin1Char(','), Qt::SkipEmptyParts))
        if (const auto trimmed = tag.trimmed(); !trimmed.isEmpty())
            tags.append(trimmed);
    if (!m_project.execute(commandText(QStringLiteral("tag_sketch"), {{QStringLiteral("feature"), sketch}, {QStringLiteral("tags"), tags}}, newId())))
        QToolTip::showText(m_sketches->viewport()->mapToGlobal(m_sketches->viewport()->rect().center()), m_project.problem(), m_sketches);
}

QMenu *ModelTree::rowMenu(const QString &id) {
    auto *menu = new QMenu(this);
    menu->setObjectName(QStringLiteral("SCR-MODEL-01.E2"));
    const auto *row = rowOf(id);
    if (!row)
        return menu;
    const auto type = row->data(0, TYPE).toString();
    if (isBoardRow(*row)) {
        if (type == LAYOUT)
            menu->addAction(tr("Open"), this, [this, id] { QTimer::singleShot(0, this, [this, id] { emit boardWanted(id); }); })->setObjectName(QStringLiteral("openBoard"));
        if (type == NETLIST)
            menu->addAction(tr("Open schematic"), this, [this] { QTimer::singleShot(0, this, &ModelTree::schematicWanted); })->setObjectName(QStringLiteral("openSchematic"));
        if (type == LAYOUT)
            addEnclosure(*menu, id);
        return menu;
    }
    if (type == QLatin1String("sketch")) {
        menu->addAction(tr("Edit sketch"), this, [this, id] { QTimer::singleShot(0, this, [this, id] { emit openWanted(id); }); })
            ->setObjectName(QStringLiteral("editSketch"));
        menu->addAction(tr("Tags…"), this, [this, id] { QTimer::singleShot(0, this, [this, id] { askTags(id); }); })
            ->setObjectName(QStringLiteral("tags"));
        menu->addAction(tr("Export for cutting…"), this, [this, id] { QTimer::singleShot(0, this, [this, id] { emit cuttingWanted(id); }); })
            ->setObjectName(QStringLiteral("exportForCutting"));
    } else if (const auto reference = m_references.constFind(id); reference != m_references.constEnd()) {
        const bool hides = !reference->isHidden;
        menu->addAction(tr("Move…"), this, [this, id] { QTimer::singleShot(0, this, [this, id] { emit moveWanted(id); }); })
            ->setObjectName(QStringLiteral("move"));
        menu->addAction(hides ? tr("Hide") : tr("Show"), this, [this, id, hides] { emit hideWanted(id, hides); })
            ->setObjectName(QStringLiteral("hide"));
    } else if (!type.isEmpty()) {
        menu->addAction(tr("Edit"), this, [this, id] { emit editWanted(id); })->setObjectName(QStringLiteral("edit"));
    }
    m_processes->addTo(*menu, id);
    m_links->addTo(*menu, id);
    addModeMenu(*menu, id);
    addEnclosure(*menu, id);
    if (type.isEmpty() || m_processes->find(id))
        menu->addAction(tr("Make it move"), this, [this, id] { QTimer::singleShot(0, this, [this, id] { emit makeItMoveWanted(id); }); })
            ->setObjectName(QStringLiteral("makeItMove"));
    auto *rename = menu->addAction(tr("Rename"), this, [this, id] { QTimer::singleShot(0, this, [this, id] { this->rename(id); }); });
    rename->setObjectName(QStringLiteral("rename"));
    rename->setShortcut(QKeySequence(Qt::Key_F2)); // shown in the menu; F2 itself is a key of the lists
    rename->setShortcutContext(Qt::WidgetShortcut);
    menu->addSeparator();
    menu->addAction(tr("Delete"), this, [this, id, type] {
            QTimer::singleShot(0, this, [this, id, type] { // not while the menu closes
                if (!type.isEmpty()) {
                    emit removeWanted(id); // as Delete in the history bar: it asks when other steps use it
                    return;
                }
                if (mayDeletePart(window(), m_project, id) &&
                    !m_project.execute(commandText(QStringLiteral("delete_part"), {{QStringLiteral("part"), id}}, newId())))
                    QToolTip::showText(m_tree->viewport()->mapToGlobal(m_tree->viewport()->rect().center()), m_project.problem(), m_tree);
            });
        })
        ->setObjectName(QStringLiteral("delete"));
    return menu;
}
