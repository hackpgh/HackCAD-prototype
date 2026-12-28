#include "test_fit_panel.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"

#include <QApplication>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QFrame>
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
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int FINE = 100; ///< Positions of the slider.

QLabel *smallWord(const QString &text) {
    auto *label = new QLabel(text);
    whenScaled(*label, [label] { label->setFont(smallFont(QApplication::font(label))); });
    return label;
}

QWidget *line() {
    auto *rule = new QFrame;
    rule->setFrameShape(QFrame::HLine);
    return rule;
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

TestFitPanel::TestFitPanel(QWidget *parent)
    : QWidget(parent), m_headline(new QLabel), m_placesHeading(operation_panel::headingOf(tr("Places"))), m_problem(new QLabel), m_blocked(new QLabel),
      m_places(new QVBoxLayout), m_build(new QWidget), m_order(new BuildOrderList), m_slider(new QSlider(Qt::Horizontal)),
      m_play(new QPushButton(tr("▶ Play"))) {
    auto *layout = operation_panel::panelLayout(*this);
    auto *fields = new QWidget; // they scroll when the window is low
    auto *column = new QVBoxLayout(fields);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 8);
    m_headline->setWordWrap(true);
    nameScreenPart(*m_headline, "SCR-WOOD-04.E1"_L1, tr("Result of the test fit"));
    column->addWidget(m_headline);

    auto *places = new QWidget;
    nameScreenPart(*places, "SCR-WOOD-04.E2"_L1, tr("Places to look at"));
    auto *placeColumn = new QVBoxLayout(places);
    placeColumn->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*placeColumn, 6);
    placeColumn->addWidget(m_placesHeading);
    placeColumn->addLayout(m_places);
    setScaledSpacing(*m_places, 6);
    m_problem->setObjectName(u"testFitProblem"_s);
    m_problem->setWordWrap(true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    placeColumn->addWidget(m_problem);
    m_problem->hide();
    column->addWidget(places);

    auto *build = new QVBoxLayout(m_build);
    build->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*build, 6);
    build->addWidget(line());
    build->addWidget(operation_panel::headingOf(tr("Build order")));
    nameScreenPart(*m_order, "SCR-WOOD-04.E3"_L1, tr("Build order"));
    build->addWidget(m_order);
    m_blocked->setObjectName(u"buildOrderBlocked"_s);
    m_blocked->setWordWrap(true);
    showsWordsFrom(*m_blocked, WordsFrom::core);
    build->addWidget(m_blocked);
    build->addWidget(operation_panel::headingOf(tr("Explode")));
    auto *explode = new QWidget;
    nameScreenPart(*explode, "SCR-WOOD-04.E4"_L1, tr("Explode"));
    auto *grid = new QVBoxLayout(explode);
    grid->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*grid, 2);
    m_slider->setRange(0, FINE);
    m_slider->setPageStep(FINE / 4);
    m_slider->setAccessibleName(tr("How far apart the parts are"));
    m_slider->setToolTip(tr("Pulls the parts apart; the model stays as it is"));
    grid->addWidget(m_slider);
    auto *ends = new QHBoxLayout;
    ends->addWidget(smallWord(tr("together")));
    ends->addStretch(1);
    ends->addWidget(smallWord(tr("apart")));
    grid->addLayout(ends);
    m_play->setObjectName(u"playBuildOrder"_s);
    m_play->setToolTip(tr("Puts the parts together one by one (Space)"));
    grid->addWidget(m_play);
    build->addWidget(explode);
    column->addWidget(m_build);
    column->addStretch(1);
    operation_panel::addScrolled(*layout, fields);

    m_print = new QPushButton(tr("Print order"));
    nameScreenPart(*m_print, "SCR-WOOD-04.E5"_L1, tr("Print order"));
    connect(m_print, &QPushButton::clicked, this, &TestFitPanel::printWanted);
    layout->addWidget(m_print);

    for (QWidget *part : {static_cast<QWidget *>(m_order), static_cast<QWidget *>(m_slider), static_cast<QWidget *>(m_play)})
        part->installEventFilter(this);
    whenScaled(*m_order, [this] { m_order->setMinimumHeight(scaled(132)); });
    connect(m_slider, &QSlider::valueChanged, this, [this](int value) { emit shareWanted(double(value) / FINE); });
    connect(m_play, &QPushButton::clicked, this, &TestFitPanel::playWanted);
    connect(m_order, &BuildOrderList::rowMoved, this, &TestFitPanel::rowMoved);
    showFound({});
    showSteps({});
}

QString TestFitPanel::headline() const { return m_headline->text(); }

void TestFitPanel::showFound(const Found &found) {
    const bool same = found.places == m_found.places && m_cards.size() == found.places.size();
    m_found = found;
    const auto count = found.places.size();
    m_headline->setText(found.joints == 0 && found.isCurrent && !found.hasFailed && count == 0 ? tr("Join two parts to test the fit")
                        : !found.isCurrent                                                     ? tr("Testing the fit …")
                        : found.hasFailed                                                      ? tr("The fit could not be tested")
                        : count == 0                                                           ? tr("✓ All joints fit")
                        : count == 1                                                           ? tr("⚠ 1 place to look at")
                                                                                               : tr("⚠ %1 places to look at").arg(count));
    colourHeadline();
    const bool hasOrder = found.joints > 0 || !found.isCurrent;
    m_build->setVisible(hasOrder);
    m_print->setEnabled(hasOrder);
    m_print->setToolTip(hasOrder ? tr("Opens the plans with the exploded sheet, which numbers the parts in this order") : tr("Join two parts first"));
    m_placesHeading->setVisible(count > 0);
    if (same)
        return;
    for (auto *card : std::as_const(m_cards)) {
        card->hide();
        card->deleteLater(); // it may be the one whose button was pressed
    }
    m_cards.clear();
    for (const auto &place : found.places) {
        auto *card = new FitCard(place);
        connect(card, &FitCard::fixWanted, this, &TestFitPanel::fixWanted);
        connect(card, &FitCard::showWanted, this, &TestFitPanel::showWanted);
        m_places->addWidget(card);
        m_cards << card;
    }
}

void TestFitPanel::colourHeadline() {
    auto colours = palette();
    const bool fits = m_found.isCurrent && !m_found.hasFailed && m_found.joints > 0 && m_found.places.isEmpty();
    if (fits)
        colours.setColor(QPalette::WindowText, rightColour(palette()));
    else if (m_found.isCurrent && (m_found.hasFailed || !m_found.places.isEmpty()))
        colours.setColor(QPalette::WindowText, checkColour(palette()));
    m_headline->setPalette(colours);
}

void TestFitPanel::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        colourHeadline();
}

void TestFitPanel::showSteps(const QList<BuildStep> &steps) {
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

void TestFitPanel::showPlace(double share, bool isPlaying, int step) {
    const QSignalBlocker quiet(*m_slider);
    m_slider->setValue(int(std::lround(share * FINE)));
    m_play->setText(isPlaying ? tr("❚❚ Pause") : tr("▶ Play"));
    if (step >= 0 && step != m_order->currentRow())
        m_order->setCurrentRow(step);
    else if (step < 0 && m_order->currentRow() >= 0 && !m_order->hasFocus())
        m_order->setCurrentRow(-1);
}

void TestFitPanel::showProblem(const QString &reason) {
    auto colours = palette();
    colours.setColor(QPalette::WindowText, wrongColour(palette()));
    m_problem->setPalette(colours);
    m_problem->setText(reason);
    m_problem->setVisible(!reason.isEmpty());
}

bool TestFitPanel::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride)
        return QWidget::eventFilter(watched, event);
    const auto *key = static_cast<QKeyEvent *>(event);
    const int way = key->key() == Qt::Key_Left ? -1 : key->key() == Qt::Key_Right ? 1 : 0;
    if ((way == 0 && key->key() != Qt::Key_Space) || (key->modifiers() & ~Qt::KeypadModifier) != Qt::NoModifier)
        return QWidget::eventFilter(watched, event);
    event->accept();
    if (event->type() == QEvent::KeyPress) {
        if (way != 0)
            emit stepWanted(way);
        else if (!key->isAutoRepeat())
            emit playWanted();
    }
    return true;
}
