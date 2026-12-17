#include "model_tree.h"

#include "interface_scale.h"
#include "screen_part.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QScopedValueRollback>
#include <QScrollBar>
#include <QSet>
#include <QSignalBlocker>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

namespace {

/** The whole body that a feature made. */
render::Item bodyOf(const QString &feature) { return {feature.toStdString(), render::Kind::body, 0}; }

constexpr int FEATURE = Qt::UserRole;  ///< The ID of the feature in its row.
constexpr int TYPE = Qt::UserRole + 1; ///< What it is.
constexpr int PART = Qt::UserRole + 2; ///< The part that it is in.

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
    : QTabWidget(parent), m_project(project), m_selection(selection), m_tree(new QTreeWidget), m_empty(emptyText(tr("No parts yet"))),
      m_sketches(new QTreeWidget), m_noSketches(emptyText(tr("No sketches yet"))) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E5"), tr("Model tree"));
    m_tree->setObjectName(QStringLiteral("parts"));
    m_tree->setAccessibleName(tr("Parts"));
    m_tree->setHeaderHidden(true);
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_tree->setFrameShape(QFrame::NoFrame);
    m_empty->setObjectName(QStringLiteral("noParts"));
    auto *parts = new QWidget;
    auto *layout = new QVBoxLayout(parts);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_tree);
    layout->addWidget(m_empty);
    addTab(parts, tr("Parts"));
    m_sketches->setObjectName(QStringLiteral("sketches"));
    m_sketches->setAccessibleName(tr("Sketches"));
    m_sketches->setHeaderHidden(true);
    m_sketches->setRootIsDecorated(false);
    m_sketches->setFrameShape(QFrame::NoFrame);
    auto *sketches = new QWidget;
    auto *sketchesLayout = new QVBoxLayout(sketches);
    sketchesLayout->setContentsMargins(0, 0, 0, 0);
    sketchesLayout->addWidget(m_sketches);
    sketchesLayout->addWidget(m_noSketches);
    addTab(sketches, tr("Sketches"));
    whenScaled(*m_tree, [this] { m_tree->setIconSize(scaled(QSize(14, 14))); });
    for (auto *list : {m_tree, m_sketches}) {
        connect(list, &QTreeWidget::itemDoubleClicked, this, [this](const QTreeWidgetItem *row) { openRow(row); });
        connect(list, &QTreeWidget::itemActivated, this, [this](const QTreeWidgetItem *row) { openRow(row); }); // Enter
    }
    connect(&project, &Project::changed, this, &ModelTree::showParts);
    connect(&selection, &Selection::changed, this, &ModelTree::showSelection);
    connect(m_tree, &QTreeWidget::itemSelectionChanged, this, &ModelTree::select);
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
                m_rows[feature.id] = step;
                if (feature.id == current)
                    m_tree->setCurrentItem(step, 0, QItemSelectionModel::NoUpdate);
            }
            row->setExpanded(!closed.contains(part.id));
        }
    }
    m_tree->setVisible(m_tree->topLevelItemCount() > 0);
    m_empty->setVisible(m_tree->topLevelItemCount() == 0);
    showSketches();
    showSelection();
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
    m_sketches->clear();
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features) {
            if (feature.type != QLatin1String("sketch"))
                continue;
            if (auto *step = m_rows.value(feature.id))
                mark(step, feature.id, feature.name);
            auto *row = new QTreeWidgetItem(m_sketches);
            row->setData(0, FEATURE, feature.id);
            row->setData(0, TYPE, feature.type);
            row->setToolTip(0, tr("%1 in %2").arg(feature.name, part.name));
            mark(row, feature.id, feature.name);
            if (feature.id == current)
                m_sketches->setCurrentItem(row);
        }
    m_sketches->setVisible(m_sketches->topLevelItemCount() > 0);
    m_noSketches->setVisible(m_sketches->topLevelItemCount() == 0);
    markRows();
}

void ModelTree::showMarks(const StepMarks &marks) {
    m_marks = marks;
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
        const bool isOut = isMarked && (mark->kind == StepMark::Kind::NotBuilt || mark->kind == StepMark::Kind::Suppressed);
        row->setData(0, Qt::ForegroundRole, isOut ? QVariant(m_tree->palette().placeholderText()) : QVariant());
        auto letters = row->font(0);
        letters.setStrikeOut(isMarked && mark->kind == StepMark::Kind::Suppressed);
        row->setFont(0, letters);
    };
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto *part = m_tree->topLevelItem(i);
        show(part);
        for (int k = 0; k < part->childCount(); ++k)
            show(part->child(k));
    }
}

void ModelTree::showOpen(const QString &sketch) {
    if (sketch == m_open)
        return;
    m_open = sketch;
    showSketches();
}

void ModelTree::openRow(const QTreeWidgetItem *row) {
    if (row->data(0, TYPE).toString() == QLatin1String("sketch"))
        QTimer::singleShot(0, this, [this, id = row->data(0, FEATURE).toString()] { emit openWanted(id); }); // not while the list works with the row
}

/** Marks the features of which something is selected. */
void ModelTree::showSelection() {
    if (m_showing)
        return;
    const QScopedValueRollback showing(m_showing, true);
    m_tree->clearSelection();
    for (const auto &item : m_selection.items())
        if (auto *row = m_rows.value(QString::fromStdString(item.body))) {
            row->setSelected(true);
            m_tree->scrollToItem(row);
        }
}

/** Selects the bodies of the marked rows; those of all its features for a part. */
void ModelTree::select() {
    if (m_showing)
        return;
    const QScopedValueRollback showing(m_showing, true);
    std::vector<render::Item> items;
    const auto take = [&](const QTreeWidgetItem *row) {
        const auto item = bodyOf(row->data(0, FEATURE).toString());
        if (std::find(items.begin(), items.end(), item) == items.end())
            items.push_back(item);
    };
    for (const auto *row : m_tree->selectedItems()) {
        emit partChosen(row->data(0, PART).toString());
        if (row->parent())
            take(row);
        for (int i = 0; i < row->childCount(); ++i)
            take(row->child(i));
    }
    m_selection.set(std::move(items));
}

Timeline::Timeline(Project &project, Selection &selection, QWidget *parent)
    : QWidget(parent), m_project(project), m_selection(selection), m_view(new QScrollArea), m_bar(new QWidget) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E11"), tr("History timeline"));
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 8, 2, 8, 2);
    auto *heading = new QLabel(tr("History"));
    auto bold = heading->font();
    bold.setBold(true);
    heading->setFont(bold);
    layout->addWidget(heading);
    m_view->setFrameShape(QFrame::NoFrame);
    m_view->setWidgetResizable(true);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); // the last step is kept in view, and Tab reaches all others
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setFocusPolicy(Qt::NoFocus);
    auto *steps = new QWidget;
    m_row = new QHBoxLayout(steps);
    m_row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_row, 4);
    m_bar->setObjectName(QStringLiteral("rollbackBar"));
    setScaledFixedSize(*m_bar, {4, 22});
    m_bar->setBackgroundRole(QPalette::Highlight);
    m_bar->setAutoFillBackground(true);
    addScaledSpace(*m_row, 8);
    m_row->addWidget(m_bar);
    m_row->addStretch();
    m_view->setWidget(steps);
    layout->addWidget(m_view, 1);
    whenScaled(*this, [this] { setFixedHeight(scaled(36)); });
    connect(&project, &Project::changed, this, &Timeline::showSteps);
    connect(&selection, &Selection::changed, this, &Timeline::showSelection);
    showSteps();
}

void Timeline::showSteps() {
    QStringList shown;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            shown << feature.id << feature.name;
    if (shown == m_shown)
        return;
    m_shown = shown;
    m_sketches.clear();
    for (auto *step : std::exchange(m_steps, {})) {
        step->hide();
        step->setParent(nullptr);
        step->deleteLater();
    }
    int at = 0;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features) {
            auto *step = new StepButton(feature.name, tr("%1 in %2").arg(feature.name, part.name));
            step->setObjectName(QStringLiteral("step-") + feature.id);
            if (feature.type == QLatin1String("sketch")) {
                m_sketches << feature.id;
                step->installEventFilter(this);
            }
            connect(step, &QToolButton::clicked, this, [this, id = feature.id, in = part.id] {
                emit partChosen(in);
                m_selection.set({bodyOf(id)});
                showSelection(); // a second click unchecks the button but changes no selection
            });
            m_row->insertWidget(at++, step);
            m_steps[feature.id] = step;
        }
    showMarks(m_marks);
    showSelection();
    QTimer::singleShot(0, m_bar, [this] { m_view->ensureWidgetVisible(m_bar); });
}

void Timeline::showSelection() {
    for (auto it = m_steps.cbegin(); it != m_steps.cend(); ++it)
        it.value()->setChecked(it.key() == m_open || m_selection.contains(bodyOf(it.key())));
}

void Timeline::showMarks(const StepMarks &marks) {
    m_marks = marks;
    for (auto it = m_steps.cbegin(); it != m_steps.cend(); ++it) {
        const auto mark = marks.constFind(it.key());
        it.value()->setMark(mark == marks.constEnd() ? std::nullopt : std::optional(*mark));
    }
}

void Timeline::showOpen(const QString &sketch) {
    m_open = sketch;
    showSelection();
}

/** Opens a sketch that is double-clicked. Enter does so as well, because Space chooses a step. */
bool Timeline::eventFilter(QObject *object, QEvent *event) {
    const bool twice = event->type() == QEvent::MouseButtonDblClick;
    const bool enter = event->type() == QEvent::KeyPress
                       && (static_cast<QKeyEvent *>(event)->key() == Qt::Key_Return || static_cast<QKeyEvent *>(event)->key() == Qt::Key_Enter);
    if (!twice && !enter)
        return QWidget::eventFilter(object, event);
    const auto id = object->objectName().mid(int(qstrlen("step-")));
    QTimer::singleShot(0, this, [this, id] { emit openWanted(id); });
    return true;
}
