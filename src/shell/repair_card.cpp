#include "repair_card.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "sketch_clash_card.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "wrapped_label.h"
#include "translations.h"

#include <QAbstractButton>
#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QScrollBar>
#include <QPen>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <initializer_list>
#include <utility>

namespace {

constexpr int WIDTH = 480; ///< Of the card, as in the mockup.
constexpr int LEAST = 360; ///< Where the view is small: three buttons beside each other.

constexpr int EDGE = 8;                         ///< Between it and the edges of the view, and what stands in the corner.
constexpr int ALL_LINES = 1000, MOST_LINES = 6; ///< Of each text: where there is room, and the first try where there is not.
constexpr int SCROLLED_LINES = 2;               ///< Of each text, where not even one line of each has room and the card scrolls.

/** A text in as many lines as it needs. The names of steps in it are typed by people. */
WrappedLabel *sentences(QLatin1StringView clause, Qt::TextElideMode leftOut) {
    auto *label = new WrappedLabel(leftOut);
    label->setObjectName(clause);
    return label;
}

constexpr int LEAST_BUTTON = 100, BUTTON_ASIDE = 20; ///< As SentenceButton has them: the width, and the room beside its text.

int widestWord(const QAbstractButton &button) {
    int widest = 0;
    for (const auto &word : button.text().split(u' ', Qt::SkipEmptyParts))
        widest = std::max(widest, button.fontMetrics().horizontalAdvance(word));
    return widest;
}

SentenceButton *button(QLatin1StringView clause, const QString &text) {
    auto *result = new SentenceButton;
    auto policy = result->sizePolicy(); // its height follows from the width it gets, and not from the one it had
    policy.setVerticalPolicy(QSizePolicy::Preferred);
    result->setSizePolicy(policy);
    result->setObjectName(clause);
    result->setText(text);
    return result;
}

/** Switches a button off and says why, or on. */
void allow(QWidget &button, const QString &effect, const QString &whyNot) {
    button.setEnabled(whyNot.isEmpty());
    button.setToolTip(whyNot.isEmpty() ? effect : whyNot);
    button.setAccessibleDescription(button.toolTip());
}

QToolButton *arrow(Qt::ArrowType type, const QString &name) {
    auto *result = new QToolButton;
    result->setArrowType(type);
    result->setAutoRaise(true);
    result->setFocusPolicy(Qt::StrongFocus);
    result->setToolTip(name);
    result->setAccessibleName(name);
    return result;
}

} // namespace

Pager::Pager(const QString &previous, const QString &next)
    : m_previous(arrow(Qt::LeftArrow, previous)), m_next(arrow(Qt::RightArrow, next)), m_text(new QLabel) {
    m_previous->setObjectName(QStringLiteral("previous"));
    m_next->setObjectName(QStringLiteral("next"));
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins({});
    setScaledSpacing(*layout, 2);
    for (auto *one : std::initializer_list<QWidget *>{m_previous, m_text, m_next})
        layout->addWidget(one);
    connect(m_previous, &QToolButton::clicked, this, [this] { step(-1); });
    connect(m_next, &QToolButton::clicked, this, [this] { step(1); });
}

void Pager::setCount(int count) {
    m_count = count;
    m_at = 0;
    write();
}

void Pager::step(int by) {
    if (m_count < 2)
        return;
    m_at = ((m_at + by) % m_count + m_count) % m_count;
    write();
    emit moved();
}

void Pager::write() {
    m_text->setText(tr("%1 of %2").arg(m_at + 1).arg(m_count));
    setHidden(m_count < 2);
}

QList<QAbstractButton *> Pager::buttons() const { return {m_previous, m_next}; }

RepairCard::RepairCard(QWidget &view, bool needsWindow)
    : FloatingCard(view, needsWindow, Edge::Line), m_sign(new QLabel), m_title(sentences(QLatin1StringView("DLG-MODEL-01.E1"), Qt::ElideMiddle)),
      m_cause(sentences(QLatin1StringView("DLG-MODEL-01.E2"), Qt::ElideRight)), m_what(sentences(QLatin1StringView("missingPart"), Qt::ElideMiddle)),
      m_match(sentences(QLatin1StringView("closestMatch"), Qt::ElideMiddle)),
      m_said(sentences(QLatin1StringView("repairSaid"), Qt::ElideRight)), m_later(sentences(QLatin1StringView("laterSteps"), Qt::ElideRight)),
      m_details(sentences(QLatin1StringView("technicalDetails"), Qt::ElideRight)), m_close(new QToolButton),
      m_area(new SteadyScrollArea), m_box(new QFrame), m_parts(new Pager(tr("Previous missing part"), tr("Next missing part"))),
      m_candidates(new Pager(tr("More alike"), tr("Less alike"))), m_use(button(QLatin1StringView("useCandidate"), {})),
      m_pick(button(QLatin1StringView("pickAnother"), tr("Pick another"))), m_letGo(button(QLatin1StringView("followNothing"), tr("Keep its shape"))),
      m_edit(button(QLatin1StringView("DLG-MODEL-01.E4"), tr("Edit"))), m_suppress(button(QLatin1StringView("DLG-MODEL-01.E5"), tr("Suppress"))),
      m_undo(button(QLatin1StringView("DLG-MODEL-01.E6"), tr("Undo last change"))), m_fix(button(QLatin1StringView("SCR-HELP-03.E3"), {})),
      m_showDetails(button(QLatin1StringView("SCR-HELP-03.E6"), tr("Details"))) {
    nameScreenPart(*this, QLatin1StringView("DLG-MODEL-01"), tr("A step needs attention"));
    m_title->setForegroundRole(QPalette::WindowText); // not that of the card, which colour() leaves alone
    m_parts->setObjectName(QStringLiteral("missingParts"));
    m_candidates->setObjectName(QStringLiteral("candidates"));
    m_close->setObjectName(QStringLiteral("closeRepair"));
    m_close->setText(QStringLiteral("✕"));
    m_close->setAutoRaise(true);
    m_close->setFocusPolicy(Qt::StrongFocus);
    m_close->setToolTip(tr("Close (Esc). The step keeps its mark"));
    m_close->setAccessibleName(tr("Close"));
    m_pick->setCheckable(true);
    m_showDetails->setCheckable(true);
    for (QWidget *one : {static_cast<QWidget *>(m_later), static_cast<QWidget *>(m_details), static_cast<QWidget *>(m_fix)})
        one->hide();
    m_showDetails->setToolTip(tr("Shows what the modelling kernel said"));
    m_showDetails->setAccessibleDescription(m_showDetails->toolTip());
    m_letGo->setToolTip(tr("The shape stays as it is and follows no edge any more"));
    m_letGo->setAccessibleDescription(m_letGo->toolTip());
    whenScaled(*this, [this] {
        auto bold = font();
        bold.setBold(true);
        m_title->setFont(bold);
        m_what->setFont(bold);
        colour();
    });

    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 12, 10, 12, 12);
    setScaledSpacing(*layout, 8);
    const auto row = [](QBoxLayout &into, int spacing) {
        auto *result = new QHBoxLayout;
        setScaledSpacing(*result, spacing);
        into.addLayout(result);
        return result;
    };
    auto *top = row(*layout, 6);
    top->addWidget(m_sign);
    top->addWidget(m_title, 1);
    top->addWidget(m_close);
    layout->addWidget(m_area, 1);

    // Only where the view is too small for a line of each text and the buttons, this part scrolls.
    auto *rest = new QWidget;
    auto *below = new QVBoxLayout(rest);
    below->setContentsMargins({});
    setScaledSpacing(*below, 8);
    below->addWidget(m_cause);
    for (QWidget *core : {static_cast<QWidget *>(m_cause), static_cast<QWidget *>(m_fix)}) // the core says why and what fits (R-APP-027 C2)
        showsWordsFrom(*core, WordsFrom::core);
    below->addWidget(m_later);
    below->addWidget(m_showDetails, 0, Qt::AlignLeading);
    below->addWidget(m_details);
    m_area->setWidget(rest);
    m_area->setFocusPolicy(Qt::NoFocus);
    m_area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    for (auto *one : {rest, m_area->viewport()}) // the card has its colour
        one->setAutoFillBackground(false);
    rest->installEventFilter(this);

    m_box->setObjectName(QStringLiteral("DLG-MODEL-01.E7"));
    auto *about = new QVBoxLayout(m_box);
    setScaledMargins(*about, 8, 8, 8, 8);
    setScaledSpacing(*about, 6);
    m_aboutWhat = row(*about, 6);
    m_aboutWhat->addWidget(m_what, 1);
    m_aboutWhat->addWidget(m_parts);
    m_aboutMatch = row(*about, 6);
    m_aboutMatch->addWidget(m_match, 1);
    m_aboutMatch->addWidget(m_candidates);
    about->addWidget(m_said);
    m_ways = row(*about, 8);
    for (auto *one : {m_use, m_pick, m_letGo})
        m_ways->addWidget(one);
    m_box->installEventFilter(this); // which draws its frame
    below->addWidget(m_box);

    m_last = row(*below, 8);
    for (auto *one : {m_fix, m_edit, m_suppress, m_undo})
        m_last->addWidget(one);
    for (auto *one : findChildren<QAbstractButton *>())
        one->installEventFilter(this);
    makeRoomToHit(*this);

    connect(m_parts, &Pager::moved, this, [this] {
        writePart();
        announce(m_what->text());
        emit moved();
    });
    connect(m_candidates, &Pager::moved, this, [this] {
        say({});
        if (const auto *one = candidate()) {
            m_match->showText(tr("Closest match: %1 · %2\u00a0% alike").arg(one->what).arg(qRound(one->likeness * 100)));
            announce(m_match->text());
        }
        emit moved();
    });
    connect(m_use, &QPushButton::clicked, this, &RepairCard::accepted);
    connect(m_pick, &QPushButton::toggled, this, &RepairCard::pickWanted);
    connect(m_letGo, &QPushButton::clicked, this, &RepairCard::letGo);
    connect(m_edit, &QPushButton::clicked, this, &RepairCard::editWanted);
    connect(m_fix, &QPushButton::clicked, this, &RepairCard::fixWanted);
    connect(m_showDetails, &QPushButton::toggled, this, [this](bool on) {
        m_details->setVisible(on);
        if (on)
            bringIntoView(m_details);
    });
    connect(m_suppress, &QPushButton::clicked, this, &RepairCard::suppressWanted);
    connect(m_undo, &QPushButton::clicked, this, &RepairCard::undoWanted);
    connect(m_close, &QToolButton::clicked, this, &RepairCard::closeWanted);
    hide();
}

const MissingPart *RepairCard::missing() const {
    return m_state.missing.isEmpty() ? nullptr : &m_state.missing[std::min<qsizetype>(m_parts->at(), m_state.missing.size() - 1)];
}

const RepairCandidate *RepairCard::candidate() const {
    const auto *part = missing();
    return !part || part->candidates.isEmpty() ? nullptr : &part->candidates[std::min<qsizetype>(m_candidates->at(), part->candidates.size() - 1)];
}

void RepairCard::show(const RepairState &state, const QString &undo) {
    const auto *before = missing();
    const auto entity = before ? before->entity : QString();
    const bool isSame = before && m_state.step.id == state.step.id;
    m_state = state;
    if (m_coach && m_coach->step != state.step.id)
        m_coach.reset();
    if (!isSame || !state.step.failed)
        m_showDetails->setChecked(false);
    const bool isSketch = !state.step.failed;
    m_title->showText(isSketch ? tr("Check %1").arg(state.step.name) : tr("%1 could not be built").arg(state.step.name));
    setAccessibleName(m_title->text());
    allow(*m_edit, isSketch ? tr("Opens the sketch") : tr("Opens its settings"), {});
    allow(*m_suppress, tr("Skips %1 and builds the later steps").arg(state.step.name), {});
    allow(*m_undo, tr("Takes back: %1").arg(undo), undo.isEmpty() ? tr("There is nothing to take back") : QString());
    {
        const QSignalBlocker quiet(m_parts);
        m_parts->setCount(int(state.missing.size()));
        for (qsizetype i = 1; isSame && i < state.missing.size(); ++i)
            if (state.missing[i].entity == entity)
                m_parts->step(int(i));
    }
    m_box->setHidden(state.missing.isEmpty());
    writePart();
    colour();
    update();
    FloatingCard::show();
}

void RepairCard::showCoach(const Coach &coach) {
    if (coach.step != m_state.step.id || !m_state.step.failed)
        return;
    m_coach = coach;
    writePart();
    update();
}

/** Of a failed step: what the coach found out, or, until it has, what the rebuild said, without the text of the kernel (SCR-HELP-03). */
QStringList RepairCard::failure() {
    const auto &step = m_state.step;
    m_fix->setVisible(m_coach && !m_coach->fix.isEmpty());
    m_fix->setText(m_coach ? m_coach->fix : QString());
    m_fix->setToolTip(tr("Uses this size: the largest that builds. Undo takes it back"));
    m_fix->setAccessibleDescription(m_fix->toolTip());
    m_later->showText(m_coach ? tr("%1 more after it").arg(m_coach->later) : QString()); // shows it: hidden again where there are none
    m_later->setVisible(m_coach && m_coach->later > 0);
    m_showDetails->setVisible(step.failed);
    m_details->showText(m_coach ? m_coach->details : tr("%1: %2").arg(step.error, step.reason));
    m_details->setVisible(step.failed && m_showDetails->isChecked());
    if (!step.failed)
        return {step.reason, step.advice};
    if (m_coach)
        return {m_coach->why, m_coach->fix.isEmpty() ? m_coach->other : QString()};
    if (step.error == QLatin1String("kernel_failure"))
        return {step.advice};
    return {step.reason, step.advice};
}

/** Writes what is known of the missing part in front. */
void RepairCard::writePart() {
    say({});
    const auto *part = missing();
    QStringList cause = failure();
    if (part && !part->reason.isEmpty())
        cause << tr("%1.").arg(part->reason);
    cause.removeAll(QString());
    m_cause->showText(cause.join(u' '));
    if (!part)
        return;
    m_what->showText(part->what == part->maker ? part->what : tr("%1 · was made by %2").arg(part->what, part->maker));
    m_candidates->setCount(int(part->candidates.size()));
    if (const auto *one = candidate())
        m_match->showText(tr("Closest match: %1 · %2\u00a0% alike").arg(one->what).arg(qRound(one->likeness * 100)));
    else
        m_match->showText(part->isFace ? tr("Nothing similar was found · click a flat face in the model")
                                      : tr("Nothing similar was found · click an edge in the model"));
    m_use->setHidden(part->candidates.isEmpty());
    m_use->setText(part->isLikely ? tr("Looks right") : tr("Use this one"));
    m_use->setToolTip(part->isFace ? tr("The sketch lies on this face from now on") : tr("The shape follows this edge from now on"));
    m_use->setAccessibleDescription(m_use->toolTip());
    m_pick->setText(!part->candidates.isEmpty() ? tr("Pick another") : part->isFace ? tr("Pick a face") : tr("Pick an edge"));
    m_pick->setToolTip(part->isFace ? tr("The next click in the model takes a flat face") : tr("The next click in the model takes an edge"));
    m_pick->setAccessibleDescription(m_pick->toolTip());
    m_letGo->setHidden(part->entity.isEmpty());
}

void RepairCard::setPicking(bool on) {
    const QSignalBlocker quiet(m_pick);
    m_pick->setChecked(on);
}

void RepairCard::say(const QString &text) {
    const bool isNews = !text.isEmpty() && text != m_said->text();
    m_said->showText(text);
    if (isNews) {
        announce(text);
        bringIntoView(m_said);
    }
}

void RepairCard::announce(const QString &text) {
    if (isHidden())
        return;
    QAccessibleAnnouncementEvent event(this, text);
    QAccessible::updateAccessibility(&event);
}

/** At once, and again when the card has its new size. */
void RepairCard::bringIntoView(QWidget *part) {
    m_inView = part;
    m_area->ensureWidgetVisible(part, 0, scaled(EDGE));
}

/** `isNarrow`: the buttons are below each other, and not beside, and each pager is below its text. */
void RepairCard::arrange(int lines, bool isNarrow) {
    for (auto *label : {m_title, m_cause, m_later, m_details, m_what, m_match, m_said})
        label->setMostLines(lines);
    for (auto *one : {m_use, m_pick, m_letGo, m_fix, m_edit, m_suppress, m_undo, m_showDetails}) // a word is not broken: where it does not fit, they stack
        one->setMinimumWidth(std::max(scaled(LEAST_BUTTON), widestWord(*one) + scaled(BUTTON_ASIDE)));
    const auto direction = isNarrow ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
    for (auto *row : {m_ways, m_last, m_aboutWhat, m_aboutMatch})
        row->setDirection(direction);
    const auto start = isNarrow ? Qt::AlignLeading : Qt::Alignment(); // below its text a pager keeps its own width, at the start of the line
    m_aboutWhat->setAlignment(m_parts, start);
    m_aboutMatch->setAlignment(m_candidates, start);
    for (auto *one : findChildren<QWidget *>()) // the layouts keep the heights of another scale or font
        one->updateGeometry();
    for (auto *one : findChildren<QLayout *>())
        one->invalidate();
}

int RepairCard::leastWidth() const {
    const auto edges = layout()->contentsMargins();
    return std::max(layout()->itemAt(0)->minimumSize().width(), m_area->widget()->layout()->totalMinimumSize().width()) + edges.left() + edges.right();
}

int RepairCard::heightIn(int width) const {
    const auto edges = layout()->contentsMargins();
    const int within = std::max(1, width - edges.left() - edges.right());
    auto *top = layout()->itemAt(0);
    const int title = std::max(top->minimumSize().height(), top->heightForWidth(within));
    return edges.top() + title + layout()->spacing() + m_area->contentHeight(within) + edges.bottom();
}

QSize RepairCard::sizeIn(const QSize &view, const QRect &corner) {
    const int edge = scaled(EDGE);
    const QSize all = view - QSize(2 * edge, 2 * edge);
    QList<QSize> rooms{all};
    if (!corner.isEmpty()) // beside what stands there, or below it
        rooms = {{corner.left() - 2 * edge, all.height()}, {all.width(), view.height() - corner.bottom() - 1 - 2 * edge}};
    // With large letters in a small window the model would hide behind it.
    const int usual = std::clamp(view.width() / 2, scaled(LEAST), scaled(WIDTH));
    for (int lines = ALL_LINES; lines > 0; lines = std::min(lines, MOST_LINES + 1) - 1) {
        arrange(lines, false);
        const int least = leastWidth();
        QSize best;
        for (const auto &room : std::as_const(rooms)) {
            int width = std::min(std::max(usual, least), room.width());
            while (width < room.width() && heightIn(width) > room.height()) // wider, when the texts are long and the view is low
                width = std::min(room.width(), width + scaled(50));
            const QSize size(width, heightIn(width));
            if (width >= least && size.height() <= room.height() && (best.isEmpty() || width < best.width()))
                best = size;
        }
        if (!best.isEmpty())
            return best;
    }
    const int bar = m_area->verticalScrollBar()->sizeHint().width();
    const auto &beside = rooms.first();
    for (const bool isNarrow : {false, true}) {
        arrange(SCROLLED_LINES, isNarrow);
        const int least = leastWidth() + bar;
        if (least > beside.width())
            continue;
        const int width = std::min(std::max(scaled(WIDTH), least), beside.width());
        return {width, std::min(heightIn(width), beside.height())};
    }
    // The view is hardly wider than what stands in its corner: there is no place beside it.
    const int width = std::max(1, all.width());
    return {width, std::clamp(heightIn(width), 1, std::max(1, all.height()))};
}

void RepairCard::enter() {
    const auto all = buttons();
    const auto first = std::ranges::find_if(all, [this](const QAbstractButton *one) { return one != m_close && one->parentWidget() != m_parts; });
    (first == all.end() ? static_cast<QAbstractButton *>(m_close) : *first)->setFocus(Qt::OtherFocusReason);
    announce(tr("%1. %2").arg(m_title->text(), m_cause->text()));
}

/** Those that can be used now, in the order in which they are read. */
QList<QAbstractButton *> RepairCard::buttons() const {
    QList<QAbstractButton *> all = m_parts->buttons() + m_candidates->buttons();
    all << m_use << m_pick << m_letGo << m_fix << m_edit << m_suppress << m_undo << m_showDetails << m_close;
    all.removeIf([this](const QAbstractButton *one) { return !one->isEnabled() || !one->isVisibleTo(this); });
    return all;
}

QColor RepairCard::lineColour() const { return m_state.step.failed ? wrongColour(palette()) : checkColour(palette()); }

bool RepairCard::arrowKey(int key) {
    if (key != Qt::Key_Up && key != Qt::Key_Down)
        return FloatingCard::arrowKey(key);
    m_candidates->step(key == Qt::Key_Down ? 1 : -1);
    return true;
}

bool RepairCard::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_box && event->type() == QEvent::Paint) {
        QPainter painter(m_box);
        const double wide = scaled(1.5);
        const auto edge = checkColour(palette());
        painter.setPen(QPen(edge, wide));
        painter.setBrush(QColor(edge.red(), edge.green(), edge.blue(), 24));
        painter.drawRect(QRectF(m_box->rect()).adjusted(wide / 2, wide / 2, -wide / 2, -wide / 2));
        return true;
    }
    if (watched == m_area->widget()) {
        if (event->type() == QEvent::Resize && m_inView)
            QMetaObject::invokeMethod(this, [this] {
                if (m_inView)
                    m_area->ensureWidgetVisible(m_inView, 0, scaled(EDGE)); }, Qt::QueuedConnection);
        return false;
    }
    if (event->type() == QEvent::FocusIn && m_area->widget()->isAncestorOf(static_cast<QWidget *>(watched)))
        bringIntoView(static_cast<QWidget *>(watched));
    return FloatingCard::eventFilter(watched, event);
}

/** The sign and the title are in the colour of what they say; a label keeps its picture. */
void RepairCard::colour() {
    const bool isFailed = m_state.step.failed;
    m_sign->setPixmap(markIcon(isFailed ? StepMark::Kind::Failed : StepMark::Kind::Check).pixmap(scaled(QSize(18, 18)), devicePixelRatioF()));
    auto colours = m_title->palette();
    const auto wanted = isFailed ? wrongColour(palette()) : checkColour(palette());
    if (colours.color(QPalette::WindowText) != wanted) {
        colours.setColor(QPalette::WindowText, wanted);
        m_title->setPalette(colours);
    }
}

void RepairCard::changeEvent(QEvent *event) {
    FloatingCard::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        QMetaObject::invokeMethod(this, &RepairCard::colour, Qt::QueuedConnection);
}
