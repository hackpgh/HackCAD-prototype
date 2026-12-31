#include "explode_panel.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStyle>
#include <QStyleOptionFocusRect>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** A label with several lines that is hidden while it is empty. */
QLabel *note(const QString &name, WordsFrom words = WordsFrom::data) {
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setWordWrap(true);
    showsWordsFrom(*label, words);
    label->hide();
    return label;
}

void showIn(QLabel &label, const QString &text) {
    label.setText(text);
    label.setVisible(!text.isEmpty());
}

} // namespace

OverlapCard::OverlapCard(const FitPlace &place, Kind kind, QWidget *parent) : QPushButton(parent), m_place(place), m_kind(kind) {
    const bool isGap = kind == Kind::gap;
    const auto words = isGap ? tr("%1 · %2 to %3", "a length, and two parts").arg(place.size, place.firstName, place.secondName)
                             : tr("%1 and %2", "two parts").arg(place.firstName, place.secondName);
    setCursor(Qt::PointingHandCursor);
    setAccessibleName(kind == Kind::clash   ? spokenOverlap(place)
                      : kind == Kind::meant ? tr("%1 and %2 overlap as intended: %3").arg(place.firstName, place.secondName, place.reason)
                                            : words);
    setToolTip(kind == Kind::meant ? tr("%1 shared · Zooms the view to this place").arg(place.size) : tr("Zooms the view to this place"));
    auto *names = new QLabel(words);
    names->setWordWrap(true);
    showsWordsFrom(*names, WordsFrom::data);
    auto *column = new QVBoxLayout(this);
    setScaledSpacing(*column, 2);
    auto *row = new QHBoxLayout;
    row->addWidget(names, 1);
    column->addLayout(row);
    if (kind == Kind::clash) {
        m_size = new QLabel(place.size);
        auto bold = m_size->font();
        bold.setBold(true);
        m_size->setFont(bold);
        showsWordsFrom(*m_size, WordsFrom::data);
        row->addWidget(m_size, 0, Qt::AlignTop);
    } else if (kind == Kind::meant) {
        auto *why = new QLabel(place.reason);
        why->setWordWrap(true);
        whenScaled(*why, [why] { why->setFont(smallFont(QApplication::font(why))); });
        showsWordsFrom(*why, WordsFrom::core);
        column->addWidget(why);
    }
    for (auto *label : findChildren<QLabel *>())
        label->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto policy = sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Expanding);
    policy.setVerticalPolicy(QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
    whenScaled(*this, [this] { layout()->setContentsMargins(scaled(8), scaled(6), scaled(8), scaled(6)); });
    colourSize();
}

QSize OverlapCard::sizeHint() const { return layout()->sizeHint(); }
QSize OverlapCard::minimumSizeHint() const { return layout()->minimumSize(); }

void OverlapCard::colourSize() {
    if (!m_size)
        return;
    auto colours = palette();
    colours.setColor(QPalette::WindowText, wrongColour(palette()));
    m_size->setPalette(colours);
}

void OverlapCard::changeEvent(QEvent *event) {
    QPushButton::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        colourSize();
}

void OverlapCard::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const double width = scaled(m_kind == Kind::clash ? 2.0 : 1.0);
    QPainterPath shape;
    shape.addRoundedRect(QRectF(rect()).adjusted(width / 2, width / 2, -width / 2, -width / 2), scaled(4.0), scaled(4.0));
    painter.fillPath(shape, palette().color(isDown() || underMouse() ? QPalette::Midlight : QPalette::Base));
    painter.setPen(QPen(m_kind == Kind::clash ? wrongColour(palette()) : palette().color(QPalette::Mid), width));
    painter.drawPath(shape);
    if (hasFocus()) {
        QStyleOptionFocusRect ring;
        ring.initFrom(this);
        ring.rect = rect().adjusted(3, 3, -3, -3);
        style()->drawPrimitive(QStyle::PE_FrameFocusRect, &ring, &painter, this);
    }
}

ExplodePanel::ExplodePanel(QWidget *parent)
    : QWidget(parent), m_controls(new ExplodeControls(ExplodeControls::Place::assembly)), m_problem(note(u"explodeProblem"_s, WordsFrom::core)),
      m_note(note(u"checksModel"_s)), m_positions(new QComboBox), m_references(new QCheckBox(tr("Include reference parts"))),
      m_state(note(u"interferenceState"_s)), m_check(new QPushButton), m_unchecked(note(u"interferenceNotes"_s, WordsFrom::core)) {
    auto *layout = operation_panel::panelLayout(*this);
    auto *fields = new QWidget;
    auto *column = new QVBoxLayout(fields);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 8);
    column->addWidget(m_controls);
    column->addWidget(m_problem);
    auto *rule = new QFrame;
    rule->setFrameShape(QFrame::HLine);
    column->addWidget(rule);
    column->addWidget(operation_panel::headingOf(tr("Interference")));
    showIn(*m_note, tr("This checks the parts as they stand in Model, as nothing is placed yet."));
    column->addWidget(m_note);

    auto *row = new QWidget;
    auto *line = new QHBoxLayout(row);
    line->setContentsMargins(0, 0, 0, 0);
    auto *word = new QLabel(tr("Positions"));
    word->setBuddy(m_positions);
    line->addWidget(word);
    line->addWidget(m_positions, 1);
    m_positions->addItem(tr("As shown"), u"shown"_s);
    m_positions->addItem(tr("All open"), u"open"_s);
    m_positions->addItem(tr("All closed"), u"closed"_s);
    m_positions->setToolTip(tr("Where the parts stand for the check: as they are now, or all sliding joints at their highest or lowest value"));
    nameScreenPart(*m_positions, "SCR-ASM-02.E7"_L1, tr("Positions"));
    column->addWidget(row);
    m_references->setChecked(true);
    m_references->setToolTip(tr("Checks bodies too that are there only for reference, as a motor that you bought"));
    nameScreenPart(*m_references, "SCR-ASM-02.E3"_L1, tr("Include reference parts"));
    column->addWidget(m_references);
    m_check->setObjectName(u"checkInterference"_s);
    column->addWidget(m_check);
    column->addWidget(m_state);

    m_overlaps = addGroup(*column, tr("⚠ Overlaps"), "SCR-ASM-02.E4"_L1, OverlapCard::Kind::clash);
    m_meant = addGroup(*column, tr("Intended fits"), "SCR-ASM-02.E5"_L1, OverlapCard::Kind::meant);
    m_nearest = addGroup(*column, tr("Tightest gap"), "SCR-ASM-02.E6"_L1, OverlapCard::Kind::gap);
    column->addWidget(m_unchecked);
    column->addStretch(1);
    operation_panel::addScrolled(*layout, fields);

    connect(m_check, &QPushButton::clicked, this, [this] { m_isRunning ? emit stopWanted() : emit checkWanted(); });
    connect(m_positions, &QComboBox::currentIndexChanged, this, &ExplodePanel::optionsChanged);
    connect(m_references, &QCheckBox::toggled, this, &ExplodePanel::optionsChanged);
    nameButton();
    colour();
}

ExplodePanel::Group ExplodePanel::addGroup(QVBoxLayout &column, const QString &heading, QLatin1StringView clause, OverlapCard::Kind kind) {
    const Group group{.box = new QWidget, .heading = operation_panel::headingOf(heading), .cards = new QVBoxLayout, .more = new QLabel, .kind = kind, .shown = {}};
    auto *rows = new QVBoxLayout(group.box);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 6);
    rows->addWidget(group.heading);
    rows->addLayout(group.cards);
    rows->addWidget(group.more);
    setScaledSpacing(*group.cards, 6);
    nameScreenPart(*group.box, clause, heading);
    group.box->hide();
    column.addWidget(group.box);
    return group;
}

QString ExplodePanel::positions() const { return m_positions->currentData().toString(); }
bool ExplodePanel::references() const { return m_references->isChecked(); }

void ExplodePanel::showBodies(int bodies, bool placed) {
    m_bodies = bodies;
    m_note->setVisible(!placed);
    m_positions->setEnabled(placed);
    nameButton();
}

/** S1: how many bodies it will look at. */
void ExplodePanel::nameButton() {
    m_check->setText(m_isRunning ? tr("Stop") : m_bodies == 1 ? tr("Check 1 body") : tr("Check %1 bodies").arg(m_bodies));
    m_check->setToolTip(m_isRunning ? tr("Ends the check; you can go on working while it runs") : tr("Looks for parts that share volume; you can go on working while it runs"));
    m_check->setEnabled(m_isRunning || m_bodies > 1);
}

void ExplodePanel::fill(Group &group, const QList<FitPlace> &places) {
    group.box->setVisible(!places.isEmpty());
    if (group.shown == places)
        return; // so that the keyboard stays on its card
    group.shown = places;
    while (auto *item = group.cards->takeAt(0)) {
        item->widget()->hide();
        item->widget()->deleteLater(); // it may be the one that was pressed
        delete item;
    }
    for (const auto &place : places.first(qMin(places.size(), MOST_CARDS))) {
        auto *card = new OverlapCard(place, group.kind);
        connect(card, &QPushButton::clicked, this, [this, card] { emit showWanted(card->place()); });
        group.cards->addWidget(card);
        card->show(); // with the text of the result, not a moment later
    }
    const auto more = places.size() - MOST_CARDS;
    group.more->setText(tr("and %1 more").arg(more));
    group.more->setVisible(more > 0);
}

void ExplodePanel::showCheck(const InterferenceCheck &check) {
    m_isRunning = check.isRunning();
    nameButton();
    showState(check);
    const auto &found = check.found();
    const Interferences nothing;
    const auto &shown = found ? *found : nothing;
    fill(m_overlaps, shown.overlaps);
    fill(m_meant, shown.meant);
    fill(m_nearest, shown.nearest ? QList<FitPlace>{*shown.nearest} : QList<FitPlace>());
    QStringList notes;
    if (!shown.unchecked.isEmpty())
        notes << tr("Not checked:") << shown.unchecked;
    if (!shown.notReached.isEmpty())
        notes << tr("Did not reach the end of its joint: %1").arg(shown.notReached.join(u", "_s));
    showIn(*m_unchecked, notes.join(u'\n'));
    colour();
}

/** S2 and S4, and what else became of the check. */
void ExplodePanel::showState(const InterferenceCheck &check) {
    const auto &found = check.found();
    QString words;
    m_tone = Tone::plain;
    if (check.isRunning()) {
        words = tr("Checking… You can go on working.");
    } else if (check.hasFailed()) {
        words = tr("The check could not be finished. Try it again.");
        m_tone = Tone::wrong;
    } else if (found) {
        const auto count = found->overlaps.size();
        const auto checked = found->checked == 1 ? tr("1 body checked.") : tr("%1 bodies checked.").arg(found->checked);
        const auto overlaps = count == 1 ? tr("1 overlap.") : tr("%1 overlaps.").arg(count);
        words = tr("%1 %2", "how many bodies were checked, and how many overlaps there are").arg(checked, overlaps);
        if (check.isOutOfDate()) {
            words = tr("Moved since this check") + u'\n' + words;
            m_tone = Tone::check;
        } else if (count == 0 && found->unchecked.isEmpty()) {
            words = u"✓ "_s + words;
            m_tone = Tone::right;
        }
    }
    showIn(*m_state, words);
    m_state->setAccessibleName(words);
}

void ExplodePanel::showProblem(const QString &reason) { showIn(*m_problem, reason); }

void ExplodePanel::enterCheck() {
    for (QWidget *above = m_check->parentWidget(); above; above = above->parentWidget())
        if (auto *area = qobject_cast<QScrollArea *>(above))
            area->ensureWidgetVisible(m_check);
    m_check->setFocus();
}

void ExplodePanel::colour() {
    const auto wrong = wrongColour(palette());
    const auto paint = [this](QWidget &label, const QColor &colour) {
        auto colours = palette();
        colours.setColor(QPalette::WindowText, colour);
        label.setPalette(colours);
    };
    paint(*m_problem, wrong);
    paint(*m_overlaps.heading, wrong);
    paint(*m_state, m_tone == Tone::right   ? rightColour(palette())
                    : m_tone == Tone::wrong ? wrong
                    : m_tone == Tone::check ? checkColour(palette())
                                            : palette().color(QPalette::WindowText));
}

void ExplodePanel::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        colour();
}
