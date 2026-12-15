#include "model_tree.h"

#include "interface_scale.h"
#include "screen_part.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QScopedValueRollback>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

/** The whole body that a feature made. */
render::Item bodyOf(const QString &feature) { return {feature.toStdString(), render::Kind::body, 0}; }

constexpr int FEATURE = Qt::UserRole; ///< The ID of the feature in its row.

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
    : QTabWidget(parent), m_project(project), m_selection(selection), m_tree(new QTreeWidget), m_empty(emptyText(tr("No parts yet"))) {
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
    addTab(emptyText(tr("No sketches yet")), tr("Sketches"));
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
            if (part.id == current)
                m_tree->setCurrentItem(row, 0, QItemSelectionModel::NoUpdate);
            for (const auto &feature : part.features) {
                auto *step = new QTreeWidgetItem(row, {feature.name});
                step->setData(0, FEATURE, feature.id);
                m_rows[feature.id] = step;
                if (feature.id == current)
                    m_tree->setCurrentItem(step, 0, QItemSelectionModel::NoUpdate);
            }
            row->setExpanded(!closed.contains(part.id));
        }
    }
    m_tree->setVisible(m_tree->topLevelItemCount() > 0);
    m_empty->setVisible(m_tree->topLevelItemCount() == 0);
    showSelection();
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
    for (auto *step : std::exchange(m_steps, {})) {
        step->hide();
        step->setParent(nullptr);
        step->deleteLater();
    }
    int at = 0;
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features) {
            auto *step = new QToolButton;
            step->setObjectName(QStringLiteral("step-") + feature.id);
            step->setText(feature.name);
            step->setToolTip(tr("%1 in %2").arg(feature.name, part.name));
            step->setAutoRaise(true);
            step->setCheckable(true);
            whenScaled(*step, [step] { step->setMinimumHeight(scaled(24)); });
            connect(step, &QToolButton::clicked, this, [this, id = feature.id] {
                m_selection.set({bodyOf(id)});
                showSelection(); // a second click unchecks the button but changes no selection
            });
            m_row->insertWidget(at++, step);
            m_steps[feature.id] = step;
        }
    showSelection();
    QTimer::singleShot(0, m_bar, [this] { m_view->ensureWidgetVisible(m_bar); });
}

void Timeline::showSelection() {
    for (auto it = m_steps.cbegin(); it != m_steps.cend(); ++it)
        it.value()->setChecked(m_selection.contains(bodyOf(it.key())));
}
