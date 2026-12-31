#include "simulation_bar.h"

#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "short_label.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QHelpEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QToolTip>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <optional>
#include <tuple>

using namespace Qt::StringLiterals;

namespace {

constexpr double SIDE = 8, NAMES = 18, TOP = 26, HIGH = 20, BETWEEN = 2, SETUPS = 10; ///< At 100 %: the names, then the line, with its gaps.
constexpr double LEAST = 3;                                                            ///< An operation is never narrower.

} // namespace

SimulationScrubber::SimulationScrubber(SimulationPlayer &player, QWidget *parent) : QWidget(parent), m_player(player) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    whenScaled(*this, [this] { updateGeometry(); });
    connect(&m_player, &SimulationPlayer::moved, this, [this] {
        update();
        if (hasFocus())
            tell();
    });
}

QSize SimulationScrubber::sizeHint() const { return {scaled(400), scaled(54)}; }
QSize SimulationScrubber::minimumSizeHint() const { return {scaled(160), scaled(54)}; }

QList<SimulationScrubber::Piece> SimulationScrubber::pieces() const {
    const auto &job = m_player.job();
    QList<Piece> all;
    double taken = 0, whole = 0;
    qsizetype count = 0;
    for (const auto &setup : job.setups) {
        count += setup.operations.size();
        taken += setup.operations.isEmpty() ? 0 : scaled(BETWEEN) * double(setup.operations.size() - 1);
    }
    taken += scaled(SETUPS) * std::max(0.0, double(job.setups.size() - 1)) + 2 * scaled(SIDE) + scaled(LEAST) * double(count);
    const double room = std::max(0.0, width() - taken);
    whole = std::max(job.length, 1e-9);
    double at = scaled(SIDE);
    for (const auto &setup : job.setups) {
        for (const auto &operation : setup.operations) {
            const double wide = scaled(LEAST) + room * (operation.end - operation.begin) / whole;
            all.push_back({&operation, at, at + wide});
            at += wide + scaled(BETWEEN);
        }
        at += scaled(SETUPS) - (setup.operations.isEmpty() ? 0 : scaled(BETWEEN));
    }
    return all;
}

double SimulationScrubber::placeOf(double seconds) const {
    const auto all = pieces();
    for (const auto &piece : all) {
        const auto &its = *piece.operation;
        if (seconds <= its.end || &piece == &all.last())
            return std::lerp(piece.left, piece.right, its.end > its.begin ? std::clamp((seconds - its.begin) / (its.end - its.begin), 0.0, 1.0) : 1);
    }
    return scaled(SIDE);
}

double SimulationScrubber::momentAt(double x) const {
    double moment = 0;
    for (const auto &piece : pieces()) {
        const auto &its = *piece.operation;
        if (x < piece.left)
            return its.begin;
        moment = std::lerp(its.begin, its.end, std::clamp((x - piece.left) / (piece.right - piece.left), 0.0, 1.0));
        if (x <= piece.right)
            break;
    }
    return moment;
}

std::optional<int> SimulationScrubber::findingAt(const QPointF &at) const {
    if (at.y() > scaled(TOP))
        return {};
    const auto &findings = m_player.job().findings;
    std::optional<int> best;
    double nearest = scaled(9.0);
    for (qsizetype i = 0; i < findings.size(); ++i)
        if (const double away = std::abs(placeOf(findings[i].moment) - at.x()); away < nearest) {
            nearest = away;
            best = int(i);
        }
    return best;
}

// trace: SCR-CAM-03.E2
void SimulationScrubber::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto &job = m_player.job();
    const auto all = pieces();
    const bool isDark = palette().color(QPalette::Window).lightness() < 128;
    const QColor tints[]{isDark ? QColor(0x2f, 0x4d, 0x74) : QColor(0xc6, 0xda, 0xf1), isDark ? QColor(0x4b, 0x3f, 0x6e) : QColor(0xd9, 0xd3, 0xec)};
    const double top = scaled(TOP), high = scaled(HIGH);
    painter.setFont(smallFont(font()));
    for (const auto &piece : all) {
        const auto setup = std::ranges::find(job.setups, piece.operation->setup, &SimulatedSetup::id) - job.setups.begin();
        const QRectF box(piece.left, top, piece.right - piece.left, high);
        painter.setPen(QPen(palette().color(QPalette::Mid), 1));
        painter.setBrush(tints[setup % 2]);
        painter.drawRoundedRect(box, scaled(2.0), scaled(2.0));
        painter.setPen(palette().color(QPalette::WindowText));
        if (const auto number = QString::number(piece.operation->number); painter.fontMetrics().horizontalAdvance(number) + scaled(2) < box.width())
            painter.drawText(box, Qt::AlignCenter, number);
        if (piece.operation == &job.setups[setup].operations.first()) {
            auto bold = smallFont(font());
            bold.setBold(true);
            painter.save();
            painter.setFont(bold);
            const auto last = std::ranges::find_if(all, [&](const Piece &one) { return one.operation == &job.setups[setup].operations.last(); });
            const double wide = std::max(0.0, last->right - piece.left);
            painter.drawText(QRectF(piece.left, 0, wide, scaled(NAMES)), Qt::AlignLeft | Qt::AlignVCenter,
                             QFontMetricsF(bold).elidedText(job.setups[setup].name, Qt::ElideRight, wide));
            painter.restore();
        }
    }
    for (const auto &finding : job.findings) {
        const double x = placeOf(finding.moment), half = scaled(7.0), base = top + scaled(2.0);
        QPainterPath mark(QPointF(x, base - 2 * half + scaled(2.0)));
        mark.lineTo(x + half, base);
        mark.lineTo(x - half, base);
        mark.closeSubpath();
        painter.setPen(QPen(palette().color(QPalette::Window), scaled(1.5)));
        painter.setBrush(wrongColour(palette()));
        painter.drawPath(mark);
    }
    if (m_player.isShown()) {
        const QRectF head(placeOf(m_player.moment().seconds) - scaled(3.0), top - scaled(5.0), scaled(6.0), high + scaled(10.0));
        painter.setPen(QPen(palette().color(QPalette::Window), scaled(1.5)));
        painter.setBrush(palette().color(QPalette::Highlight));
        painter.drawRoundedRect(head, scaled(3.0), scaled(3.0));
    }
    if (hasFocus()) {
        painter.setPen(QPen(palette().color(QPalette::Highlight), scaled(1.5)));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), scaled(4.0), scaled(4.0));
    }
}

void SimulationScrubber::mousePressEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton)
        return;
    if (const auto finding = findingAt(event->position()))
        emit findingWanted(*finding);
    else
        m_player.seek(momentAt(event->position().x()));
}

void SimulationScrubber::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton)
        m_player.seek(momentAt(event->position().x()));
}

// trace: SCR-CAM-03.A1, R-CAM-021.C4
void SimulationScrubber::keyPressEvent(QKeyEvent *event) {
    const double now = m_player.moment().seconds;
    switch (event->key()) {
    case Qt::Key_Left:
    case Qt::Key_Down:
        m_player.seek(now - 1);
        break;
    case Qt::Key_Right:
    case Qt::Key_Up:
        m_player.seek(now + 1);
        break;
    case Qt::Key_PageUp:
    case Qt::Key_PageDown:
        m_player.goToOperation(event->key() == Qt::Key_PageDown);
        break;
    case Qt::Key_Home:
        m_player.seek(0);
        break;
    case Qt::Key_End:
        m_player.seek(m_player.job().length);
        break;
    case Qt::Key_Space:
        m_player.toggle();
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
    m_told.clear(); // a key is always answered
    tell();
}

bool SimulationScrubber::event(QEvent *event) {
    if (event->type() == QEvent::ToolTip) {
        const auto *help = static_cast<QHelpEvent *>(event);
        const auto &job = m_player.job();
        if (const auto finding = findingAt(help->pos())) {
            const auto &one = job.findings[*finding];
            QToolTip::showText(help->globalPos(), u"%1\n%2 · %3"_s.arg(troubleName(one.kind), job.placeOf(one), one.text), this);
        } else if (const auto *operation = job.at(momentAt(help->pos().x()))) {
            QToolTip::showText(help->globalPos(), u"%1 %2 · %3"_s.arg(operation->number).arg(operation->name, operation->time), this);
        }
        return true;
    }
    return QWidget::event(event);
}

QString SimulationScrubber::spoken() const {
    const auto &job = m_player.job();
    const auto &moment = m_player.moment();
    const auto *operation = job.operation(moment.operation);
    return operation ? tr("Operation %1, %2, %3", "a number, a name and a time").arg(operation->number).arg(operation->name, clockText(moment.seconds)) : QString();
}

/** Says the operation and the time after a key, and while it plays only when another operation begins. */
void SimulationScrubber::tell() {
    const auto &operation = m_player.moment().operation;
    if (m_told == operation)
        return;
    m_told = operation;
    const auto words = spoken();
    setAccessibleDescription(words);
    QAccessibleAnnouncementEvent event(this, words);
    QAccessible::updateAccessibility(&event);
}

SimulationBar::SimulationBar(SimulationPlayer &player, QWidget *parent)
    : QWidget(parent), m_player(player), m_scrubber(new SimulationScrubber(player)), m_play(new QPushButton), m_step(new QPushButton(tr("Step"))),
      m_speeds(new QButtonGroup(this)), m_place(new ShortLabel(ShortLabel::Asks, Qt::ElideMiddle)) {
    setObjectName(u"simulationBar"_s);
    setAutoFillBackground(true);
    nameScreenPart(*m_scrubber, QLatin1StringView("SCR-CAM-03.E2"), tr("Time line of the job"));
    m_scrubber->setToolTip(tr("Drag to any move"));
    auto *column = new QVBoxLayout(this);
    column->setSpacing(0);
    setScaledMargins(*column, 8, 4, 8, 4);
    column->addWidget(m_scrubber);
    auto *buttons = new QWidget;
    nameScreenPart(*buttons, QLatin1StringView("SCR-CAM-03.E1"), tr("Playback"));
    auto *row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*row, 6);
    m_play->setObjectName(u"simulationPlay"_s);
    m_step->setObjectName(u"simulationStep"_s);
    m_step->setToolTip(tr("Goes to the end of this move of the bit"));
    row->addWidget(m_play);
    row->addWidget(m_step);
    auto *word = quietLabel(tr("Speed"));
    row->addWidget(word);
    using Speed = SimulationPlayer::Speed;
    for (const auto &[text, name, speed, tip] : {std::tuple{tr("1×"), u"speed1"_s, Speed::One, tr("As fast as the machine")}, std::tuple{tr("10×"), u"speed10"_s, Speed::Ten, tr("Ten times as fast as the machine")},
                                                 std::tuple{tr("50×"), u"speed50"_s, Speed::Fifty, tr("Fifty times as fast as the machine")}, std::tuple{tr("Fit to 30 s"), u"speedFit"_s, Speed::Fit, tr("The whole job in 30 seconds")}}) {
        auto *button = new QPushButton(text);
        button->setObjectName(name);
        button->setCheckable(true);
        button->setToolTip(tip);
        button->setAccessibleName(tr("Speed %1").arg(text));
        m_speeds->addButton(button, int(speed));
        row->addWidget(button);
    }
    row->addStretch(1);
    m_place->setObjectName(u"simulationPlace"_s);
    showsWordsFrom(*m_place, WordsFrom::data);
    row->addWidget(m_place);
    column->addWidget(buttons);

    connect(m_play, &QPushButton::clicked, &m_player, &SimulationPlayer::toggle);
    connect(m_step, &QPushButton::clicked, &m_player, &SimulationPlayer::step);
    connect(m_speeds, &QButtonGroup::idClicked, &m_player, [this](int speed) { m_player.setSpeed(Speed(speed)); });
    connect(&m_player, &SimulationPlayer::moved, this, &SimulationBar::refresh);
    connect(&m_player, &SimulationPlayer::stateChanged, this, &SimulationBar::refresh);
    // As wide as the longer word, so that nothing moves when it plays.
    whenScaled(*m_play, [this] {
        m_play->setMinimumWidth(0);
        int wide = 0;
        for (const auto &word : {tr("Pause"), tr("Play")}) {
            m_play->setText(word);
            wide = std::max(wide, m_play->sizeHint().width());
        }
        m_play->setMinimumWidth(wide);
        refresh();
    });
}

QString SimulationBar::shown() const {
    const auto &job = m_player.job();
    const auto *operation = job.operation(m_player.moment().operation);
    if (!operation)
        return {};
    const auto setup = std::ranges::find(job.setups, operation->setup, &SimulatedSetup::id);
    return u"%1 · %2 %3 · %4"_s.arg(setup->name).arg(operation->number).arg(operation->name, clockText(m_player.moment().seconds));
}

void SimulationBar::refresh() {
    m_play->setText(m_player.isPlaying() ? tr("Pause") : tr("Play"));
    m_speeds->button(int(m_player.speed()))->setChecked(true);
    m_place->showText(shown());
}
