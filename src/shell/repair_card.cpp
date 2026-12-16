#include "repair_card.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "sketch_clash_card.h"
#include "theme.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPen>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

namespace {

constexpr int WIDTH = 480; ///< Of the card, as in the mockup.
constexpr int LEAST = 360; ///< Where the view is small: three buttons beside each other.

/** A text in as many lines as it needs. The names of steps in it are typed by people. */
QLabel *sentences(QLatin1StringView clause) {
    auto *label = new QLabel;
    label->setObjectName(clause);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    return label;
}

void setWords(QLabel &label, const QString &text) {
    label.setText(text);
    label.setAccessibleName(text);
    label.setHidden(text.isEmpty());
}

SentenceButton *button(QLatin1StringView clause, const QString &text) {
    auto *result = new SentenceButton;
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
    : QFrame(&view), m_sign(new QLabel), m_title(sentences(QLatin1StringView("DLG-MODEL-01.E1"))),
      m_cause(sentences(QLatin1StringView("DLG-MODEL-01.E2"))), m_what(sentences(QLatin1StringView("missingPart"))),
      m_match(sentences(QLatin1StringView("closestMatch"))), m_said(sentences(QLatin1StringView("repairSaid"))), m_close(new QToolButton),
      m_box(new QFrame), m_parts(new Pager(tr("Previous missing part"), tr("Next missing part"))),
      m_candidates(new Pager(tr("More alike"), tr("Less alike"))), m_use(button(QLatin1StringView("useCandidate"), {})),
      m_pick(button(QLatin1StringView("pickAnother"), tr("Pick another"))), m_letGo(button(QLatin1StringView("followNothing"), tr("Keep its shape"))),
      m_edit(button(QLatin1StringView("DLG-MODEL-01.E4"), tr("Edit"))), m_suppress(button(QLatin1StringView("DLG-MODEL-01.E5"), tr("Suppress"))),
      m_undo(button(QLatin1StringView("DLG-MODEL-01.E6"), tr("Undo last change"))) {
    nameScreenPart(*this, QLatin1StringView("DLG-MODEL-01"), tr("A step needs attention"));
    if (needsWindow) {
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
    }
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    m_title->setForegroundRole(QPalette::WindowText); // not that of the card, which colour() leaves alone
    setCursor(Qt::ArrowCursor);
    m_parts->setObjectName(QStringLiteral("missingParts"));
    m_candidates->setObjectName(QStringLiteral("candidates"));
    m_close->setObjectName(QStringLiteral("closeRepair"));
    m_close->setText(QStringLiteral("✕"));
    m_close->setAutoRaise(true);
    m_close->setFocusPolicy(Qt::StrongFocus);
    m_close->setToolTip(tr("Close (Esc). The step keeps its mark"));
    m_close->setAccessibleName(tr("Close"));
    m_pick->setCheckable(true);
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
    layout->addWidget(m_cause);

    m_box->setObjectName(QStringLiteral("DLG-MODEL-01.E7"));
    auto *about = new QVBoxLayout(m_box);
    setScaledMargins(*about, 8, 8, 8, 8);
    setScaledSpacing(*about, 6);
    auto *what = row(*about, 6);
    what->addWidget(m_what, 1);
    what->addWidget(m_parts);
    auto *match = row(*about, 6);
    match->addWidget(m_match, 1);
    match->addWidget(m_candidates);
    about->addWidget(m_said);
    auto *ways = row(*about, 8);
    for (auto *one : {m_use, m_pick, m_letGo})
        ways->addWidget(one);
    m_box->installEventFilter(this); // which draws its frame
    layout->addWidget(m_box);

    auto *last = row(*layout, 8);
    for (auto *one : {m_edit, m_suppress, m_undo})
        last->addWidget(one);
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
            setWords(*m_match, tr("Closest match: %1 · %2\u00a0% alike").arg(one->what).arg(qRound(one->likeness * 100)));
            announce(m_match->text());
        }
        emit moved();
    });
    connect(m_use, &QPushButton::clicked, this, &RepairCard::accepted);
    connect(m_pick, &QPushButton::toggled, this, &RepairCard::pickWanted);
    connect(m_letGo, &QPushButton::clicked, this, &RepairCard::letGo);
    connect(m_edit, &QPushButton::clicked, this, &RepairCard::editWanted);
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
    const bool isSketch = !state.step.failed;
    setWords(*m_title, isSketch ? tr("Check %1").arg(state.step.name) : tr("%1 could not be built").arg(state.step.name));
    setAccessibleName(m_title->text());
    allow(*m_edit, tr("Opens the sketch"), isSketch ? QString() : tr("Not built yet: changing a step after it was made. Undo takes the change back"));
    allow(*m_suppress, {}, tr("Not built yet: switching a step off"));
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
    QFrame::show();
}

/** Writes what is known of the missing part in front. */
void RepairCard::writePart() {
    say({});
    const auto *part = missing();
    QStringList cause{m_state.step.reason, m_state.step.advice};
    if (part && !part->reason.isEmpty())
        cause << tr("%1.").arg(part->reason);
    cause.removeAll(QString());
    setWords(*m_cause, cause.join(u' '));
    if (!part)
        return;
    setWords(*m_what, part->what == part->maker ? part->what : tr("%1 · was made by %2").arg(part->what, part->maker));
    m_candidates->setCount(int(part->candidates.size()));
    if (const auto *one = candidate())
        setWords(*m_match, tr("Closest match: %1 · %2\u00a0% alike").arg(one->what).arg(qRound(one->likeness * 100)));
    else
        setWords(*m_match, part->isFace ? tr("Nothing similar was found · click a flat face in the model")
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
    setWords(*m_said, text);
    if (isNews)
        announce(text);
}

void RepairCard::announce(const QString &text) {
    if (isHidden())
        return;
    QAccessibleAnnouncementEvent event(this, text);
    QAccessible::updateAccessibility(&event);
}

QSize RepairCard::sizeIn(const QSize &room) {
    const int most = std::max(1, room.width() - scaled(16));
    // With large letters in a small window the model would hide behind it.
    int width = std::min(std::clamp(room.width() / 2, scaled(LEAST), scaled(WIDTH)), most);
    for (auto *one : findChildren<QLayout *>()) // nobody tells them of another font
        one->invalidate();
    while (width < most && layout()->totalHeightForWidth(width) > room.height()) // wider, when the texts are long and the view is low
        width = std::min(most, width + scaled(50));
    return {width, std::min(layout()->totalHeightForWidth(width), room.height())};
}

void RepairCard::enter() {
    const auto all = buttons();
    const auto first = std::ranges::find_if(all, [this](const QAbstractButton *one) { return one != m_close && one->parentWidget() != m_parts; });
    (first == all.end() ? static_cast<QAbstractButton *>(m_close) : *first)->setFocus(Qt::OtherFocusReason);
    announce(tr("%1. %2").arg(m_title->text(), m_cause->text()));
}

bool RepairCard::isEntered() const {
    const auto *focus = window()->focusWidget();
    return focus && isAncestorOf(focus);
}

/** Those that can be used now, in the order in which they are read. */
QList<QAbstractButton *> RepairCard::buttons() const {
    QList<QAbstractButton *> all = m_parts->buttons() + m_candidates->buttons();
    all << m_use << m_pick << m_letGo << m_edit << m_suppress << m_undo << m_close;
    all.removeIf([this](const QAbstractButton *one) { return !one->isEnabled() || !one->isVisibleTo(this); });
    return all;
}

/** Moves the focus; a Mac leaves buttons out when Tab looks for the next control. */
void RepairCard::step(int by) {
    const auto all = buttons();
    const auto i = all.indexOf(qobject_cast<QAbstractButton *>(window()->focusWidget()));
    all[i < 0 ? 0 : (i + by + all.size()) % all.size()]->setFocus(Qt::TabFocusReason);
}

bool RepairCard::focusNextPrevChild(bool next) {
    step(next ? 1 : -1);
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
    if (event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_Left || key == Qt::Key_Right) {
            step(key == Qt::Key_Right ? 1 : -1);
            return true;
        }
        if (key == Qt::Key_Up || key == Qt::Key_Down) {
            m_candidates->step(key == Qt::Key_Down ? 1 : -1);
            return true;
        }
    }
    return QFrame::eventFilter(watched, event);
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
    QFrame::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        QMetaObject::invokeMethod(this, &RepairCard::colour, Qt::QueuedConnection);
}

void RepairCard::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    const int wide = scaled(2);
    painter.setPen(QPen(m_state.step.failed ? wrongColour(palette()) : checkColour(palette()), wide, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    painter.drawRect(QRectF(rect()).adjusted(wide / 2.0, wide / 2.0, -wide / 2.0, -wide / 2.0));
}
