#include "explode_controls.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"

#include <QApplication>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace {

constexpr int FINE = 100; ///< Positions of the slider.

QLabel *smallWord(const QString &text) {
    auto *label = new QLabel(text);
    whenScaled(*label, [label] { label->setFont(smallFont(QApplication::font(label))); });
    return label;
}

} // namespace

BuildOrderList::BuildOrderList(QWidget *parent) : QListWidget(parent) {
    setDragDropMode(QAbstractItemView::InternalMove);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setTextElideMode(Qt::ElideRight);
    showsWordsFrom(*this, WordsFrom::data);
    setToolTip(tr("Drag a part to another place in the order, or press Alt and an arrow key"));
}

void BuildOrderList::showSteps(const QList<BuildStep> &steps) {
    const QSignalBlocker quiet(*this);
    const int row = currentRow();
    clear();
    int number = 0;
    for (const auto &step : steps) {
        ++number;
        const bool isBlocked = !step.warning.isEmpty();
        auto *item = new QListWidgetItem(u"≡  %1  %2%3"_s.arg(number).arg(step.name, isBlocked ? u"  ⚠"_s : QString()), this);
        item->setToolTip(isBlocked ? step.warning : step.onto.isEmpty() ? QString() : tr("Goes on %1").arg(step.onto));
        item->setData(Qt::AccessibleTextRole, isBlocked ? tr("Step %1, %2. %3").arg(number).arg(step.name, step.warning)
                                                        : tr("Step %1, %2").arg(number).arg(step.name));
    }
    setCurrentRow(std::min(row, count() - 1));
}

void BuildOrderList::dragEnterEvent(QDragEnterEvent *event) {
    if (event->source() == this)
        QListWidget::dragEnterEvent(event);
    else
        event->ignore();
}

void BuildOrderList::dragMoveEvent(QDragMoveEvent *event) {
    if (event->source() == this)
        QListWidget::dragMoveEvent(event);
    else
        event->ignore();
}

/** Moves nothing by itself: the rows come anew with the order that the core has then. */
void BuildOrderList::dropEvent(QDropEvent *event) {
    const int from = currentRow();
    const auto at = event->position().toPoint();
    const auto *on = itemAt(at);
    int to = on ? row(on) : count();
    if (on && at.y() > visualItemRect(on).center().y())
        ++to;
    if (to > from)
        --to; // its own row is gone by then
    stopAutoScroll();
    setState(NoState);
    viewport()->update();
    if (event->source() != this || from < 0)
        return event->ignore();
    event->setDropAction(Qt::CopyAction); // or Qt would take the row away afterwards
    event->accept();
    if (to != from)
        QMetaObject::invokeMethod(this, [this, from, to] { emit rowMoved(from, to); }, Qt::QueuedConnection);
}

void BuildOrderList::keyPressEvent(QKeyEvent *event) {
    const int way = event->key() == Qt::Key_Up ? -1 : event->key() == Qt::Key_Down ? 1 : 0;
    if (way == 0 || !event->modifiers().testFlag(Qt::AltModifier))
        return QListWidget::keyPressEvent(event);
    const int from = currentRow(), to = from + way;
    if (from >= 0 && to >= 0 && to < count()) {
        setCurrentRow(to); // the selection goes along
        emit rowMoved(from, to);
    }
}

ExplodeControls::ExplodeControls(Place place, QWidget *parent)
    : QWidget(parent), m_blocked(new QLabel), m_order(new BuildOrderList), m_slider(new QSlider(Qt::Horizontal)), m_play(new QPushButton(tr("▶ Play"))) {
    const bool isTestFit = place == Place::testFit;
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 6);

    auto *explode = new QWidget;
    nameScreenPart(*explode, isTestFit ? "SCR-WOOD-04.E4"_L1 : "SCR-ASM-02.E1"_L1, tr("Explode"));
    auto *grid = new QVBoxLayout(explode);
    grid->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*grid, 2);
    m_slider->setRange(0, FINE);
    m_slider->setPageStep(FINE / 4);
    m_slider->setAccessibleName(tr("How far apart the parts are"));
    m_slider->setToolTip(isTestFit ? tr("Pulls the parts apart; the model stays as it is") : tr("Pulls the parts apart, the last one first; the assembly stays as it is"));
    grid->addWidget(m_slider);
    auto *ends = new QHBoxLayout;
    ends->addWidget(smallWord(isTestFit ? tr("together") : tr("Assembled")));
    ends->addStretch(1);
    ends->addWidget(smallWord(isTestFit ? tr("apart") : tr("Exploded")));
    grid->addLayout(ends);
    m_play->setObjectName(u"playBuildOrder"_s);
    m_play->setToolTip(tr("Puts the parts together one by one (Space)"));
    grid->addWidget(m_play);
    m_play->setVisible(isTestFit);

    if (!isTestFit) {
        column->addWidget(operation_panel::headingOf(tr("Explode")));
        column->addWidget(explode);
    }
    column->addWidget(operation_panel::headingOf(tr("Build order")));
    nameScreenPart(*m_order, isTestFit ? "SCR-WOOD-04.E3"_L1 : "SCR-ASM-02.E2"_L1, tr("Build order"));
    column->addWidget(m_order);
    m_blocked->setObjectName(u"buildOrderBlocked"_s);
    m_blocked->setWordWrap(true);
    showsWordsFrom(*m_blocked, WordsFrom::core);
    column->addWidget(m_blocked);
    if (isTestFit) {
        column->addWidget(operation_panel::headingOf(tr("Explode")));
        column->addWidget(explode);
    }

    for (QWidget *part : {static_cast<QWidget *>(m_order), static_cast<QWidget *>(m_slider), static_cast<QWidget *>(m_play)})
        part->installEventFilter(this);
    whenScaled(*m_order, [this] { m_order->setMinimumHeight(scaled(132)); });
    connect(m_slider, &QSlider::valueChanged, this, [this](int value) { emit shareWanted(double(value) / FINE); });
    connect(m_play, &QPushButton::clicked, this, &ExplodeControls::playWanted);
    connect(m_order, &BuildOrderList::rowMoved, this, &ExplodeControls::rowMoved);
    showSteps({});
}

void ExplodeControls::showSteps(const QList<BuildStep> &steps) {
    m_order->showSteps(steps);
    QStringList blocked;
    for (const auto &step : steps)
        if (!step.warning.isEmpty())
            blocked << u"⚠ "_s + step.warning;
    m_blocked->setText(blocked.join(u'\n'));
    m_blocked->setVisible(!blocked.isEmpty());
    m_slider->setEnabled(steps.size() > 1);
    m_play->setEnabled(steps.size() > 1);
}

void ExplodeControls::showPlace(const ExplodedView &shown) {
    const QSignalBlocker quiet(*m_slider);
    m_slider->setValue(int(std::lround(shown.share() * FINE)));
    m_play->setText(shown.isPlaying() ? tr("❚❚ Pause") : tr("▶ Play"));
    if (const int step = shown.current(); step >= 0 && step != m_order->currentRow())
        m_order->setCurrentRow(step);
    else if (step < 0 && m_order->currentRow() >= 0 && !m_order->hasFocus())
        m_order->setCurrentRow(-1);
}

bool ExplodeControls::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride)
        return QWidget::eventFilter(watched, event);
    const auto *key = static_cast<QKeyEvent *>(event);
    const auto way = buildOrderWay(*key);
    if (!way)
        return QWidget::eventFilter(watched, event);
    event->accept();
    if (event->type() == QEvent::KeyPress) {
        if (*way != 0)
            emit stepWanted(*way);
        else if (!key->isAutoRepeat())
            emit playWanted();
    }
    return true;
}
