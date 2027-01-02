#include "motion_graph.h"

#include "interface_scale.h"
#include "motion_player.h"
#include "theme.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QFontInfo>
#include <QFontMetricsF>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr double TOP = 24, BOTTOM = 6, GAP = 6, NAMES = 150; ///< At 100 %: the room for the cursor's box, and the widest name at the end of a curve.
constexpr double LEAST = 54;                                 ///< A lower one has no curves, as nobody could read them.
constexpr double SPOT = 3;                                   ///< The radius of the circle at the lowest and the highest value.

/** The step of a scale with about so many lines: 1, 2 or 5 times a power of ten. */
double stepFor(double range, double lines) {
    const double rough = range / std::max(lines, 1.0), power = std::pow(10, std::floor(std::log10(rough)));
    for (const double factor : {1.0, 2.0, 5.0})
        if (factor * power >= rough * (1 - 1e-9))
            return factor * power;
    return 10 * power;
}

/** A number on a scale, with as many digits as its step needs. */
QString onScale(double value, double step) {
    const int decimals = std::max(0, -int(std::floor(std::log10(step) + 1e-9)));
    return QString::number(std::abs(value) < step / 1e6 ? 0 : value, 'f', decimals);
}

bool isDark(const QPalette &palette) { return palette.color(QPalette::Window).lightness() < 128; }

/** Colours that members with a colour vision deficiency can tell apart too. */
QColor colourOf(qsizetype curve, const QPalette &palette) {
    static constexpr std::array<QRgb, 6> LIGHT{0xff0b63b5, 0xffb34700, 0xff6a3d9a, 0xff00694f, 0xff9c1458, 0xff5a4a00};
    static constexpr std::array<QRgb, 6> DARK{0xff6fb3ff, 0xffffa95c, 0xffc9a6ff, 0xff5fd6b0, 0xffff8fc4, 0xffe3cf57};
    return QColor::fromRgb((isDark(palette) ? DARK : LIGHT)[std::size_t(curve) % LIGHT.size()]);
}

} // namespace

MotionGraph::MotionGraph(MotionPlayer &player, QWidget *parent) : QWidget(parent), m_player(player) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setCursor(Qt::SplitHCursor);
    whenScaled(*this, [this] {
        measure();
        updateGeometry();
    });
    connect(&player, &MotionPlayer::moved, this, qOverload<>(&QWidget::update));
}

QSize MotionGraph::sizeHint() const { return {scaled(480), scaled(150)}; }
/** In a low window with large letters it gives up height, down to the box of the cursor: otherwise it would lie over the buttons of the view. */
QSize MotionGraph::minimumSizeHint() const { return {scaled(240), scaled(30)}; }

void MotionGraph::show(const QList<MotionCurve> &curves, double length, bool isOutOfDate) {
    m_curves = curves;
    m_length = length;
    m_isGrey = isOutOfDate;
    measure();
}

/** Works out the scales and the room beside the curves. */
void MotionGraph::measure() {
    m_axes.clear();
    for (const auto &curve : std::as_const(m_curves)) {
        auto axis = std::ranges::find(m_axes, curve.unit.text, [](const Axis &one) { return one.unit.text; });
        if (axis == m_axes.end()) {
            m_axes << Axis{.unit = curve.unit, .low = std::numeric_limits<double>::infinity(), .high = -std::numeric_limits<double>::infinity()};
            axis = m_axes.end() - 1;
        }
        for (const double value : curve.values) {
            axis->low = std::min(axis->low, value / curve.unit.per);
            axis->high = std::max(axis->high, value / curve.unit.per);
        }
    }
    const QFontMetricsF metrics(smallFont(font()));
    const double lines = std::max(2.0, (height() - scaled(TOP) - scaled(BOTTOM)) / (2.2 * metrics.height()));
    QList<double> wide;
    for (auto &axis : m_axes) {
        if (!(axis.low <= axis.high))
            axis.low = axis.high = 0;
        if (axis.high - axis.low < 1e-3) { // it stands still: a scale around its value
            axis.low -= 1;
            axis.high += 1;
        }
        axis.step = stepFor(axis.high - axis.low, lines);
        axis.low = std::floor(axis.low / axis.step + 1e-6) * axis.step;
        axis.high = std::ceil(axis.high / axis.step - 1e-6) * axis.step;
        wide << std::max(metrics.horizontalAdvance(onScale(axis.low, axis.step) + axis.unit.text), metrics.horizontalAdvance(onScale(axis.high, axis.step) + axis.unit.text));
    }
    m_names = 0;
    for (const auto &curve : std::as_const(m_curves))
        m_names = std::max(m_names, metrics.horizontalAdvance(curve.name) + 1);
    m_names = std::min({m_names, scaled(NAMES), width() / 4.0});
    m_left = scaled(2 * GAP) + wide.value(0);
    m_right = scaled(2 * GAP) + m_names + (wide.size() > 1 ? wide[1] + scaled(GAP) : 0);
    redraw();
    emit scaleChanged();
}

void MotionGraph::redraw() {
    m_drawn = {};
    update();
}

double MotionGraph::placeOf(double seconds) const {
    const double room = std::max(1.0, width() - m_left - m_right);
    return m_left + (m_length > 0 ? room * seconds / m_length : 0);
}

double MotionGraph::momentAt(double x) const {
    const double room = std::max(1.0, width() - m_left - m_right);
    return std::clamp((x - m_left) / room, 0.0, 1.0) * m_length;
}

const MotionGraph::Axis &MotionGraph::axisOf(const MotionCurve &curve) const {
    return *std::ranges::find(m_axes, curve.unit.text, [](const Axis &one) { return one.unit.text; });
}

double MotionGraph::heightOf(const MotionCurve &curve, double value) const {
    const auto &axis = axisOf(curve);
    const double top = scaled(TOP), bottom = height() - scaled(BOTTOM);
    return bottom - (value / curve.unit.per - axis.low) / (axis.high - axis.low) * (bottom - top);
}

// trace: R-MOT-008.C7, R-MOT-008.C11, UXR-MOTION-002.C2
QPen MotionGraph::penOf(qsizetype curve) const {
    const auto &its = m_curves[curve];
    qsizetype number = 0; // among those of its run
    for (qsizetype i = 0; i < curve; ++i)
        number += m_curves[i].isBefore == its.isBefore ? 1 : 0;
    const auto colour = m_isGrey ? palette().color(QPalette::Disabled, QPalette::WindowText) : colourOf(number, palette());
    QPen pen(colour, scaled(its.isBefore ? 1.3 : 2.2));
    pen.setCapStyle(Qt::FlatCap);
    pen.setJoinStyle(Qt::RoundJoin);
    if (its.isBefore) {
        pen.setDashPattern({5, 4 + double(number)});
        return pen;
    }
    static const std::array<QList<qreal>, 6> STYLES{QList<qreal>{}, {7, 2, 1, 2}, {1, 1.6}, {7, 2, 1, 2, 1, 2}, {12, 2}, {3, 1.5, 3, 4}};
    if (const auto &style = STYLES[std::size_t(number) % STYLES.size()]; !style.isEmpty())
        pen.setDashPattern(style);
    return pen;
}

void MotionGraph::drawCurves(QPainter &painter) const {
    const double top = scaled(TOP), bottom = height() - scaled(BOTTOM), left = m_left, right = width() - m_right;
    const QFontMetricsF metrics(painter.font());
    const auto text = palette().color(QPalette::WindowText);
    auto faint = text;
    faint.setAlphaF(0.18F);
    for (qsizetype i = 0; i < m_axes.size(); ++i) {
        const auto &axis = m_axes[i];
        const int count = int(std::lround((axis.high - axis.low) / axis.step));
        for (int line = 0; line <= count; ++line) {
            const double y = bottom - (bottom - top) * line / count;
            if (i == 0) {
                painter.setPen(QPen(faint, 1));
                painter.drawLine(QPointF(left, y), QPointF(right, y));
            }
            if (i > 1)
                continue;
            painter.setPen(text);
            const auto words = onScale(axis.low + line * axis.step, axis.step) + axis.unit.text;
            const QRectF room = i == 0 ? QRectF(0, y - metrics.height() / 2, left - scaled(GAP), metrics.height()) : QRectF(right + scaled(GAP), y - metrics.height() / 2, width(), metrics.height());
            painter.drawText(room, (i == 0 ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, words);
        }
    }
    for (qsizetype i = 0; i < m_curves.size(); ++i) {
        const auto &curve = m_curves[i];
        QPolygonF line;
        for (qsizetype n = 0; n < std::min(curve.times.size(), curve.values.size()); ++n)
            line << QPointF(placeOf(curve.times[n]), heightOf(curve, curve.values[n]));
        if (line.isEmpty())
            continue;
        painter.setPen(penOf(i));
        painter.setBrush(Qt::NoBrush);
        painter.drawPolyline(line);
        if (curve.isBefore)
            continue;
        const auto [lowest, highest] = std::ranges::minmax_element(curve.values);
        painter.setPen(QPen(penOf(i).color(), scaled(1.5)));
        painter.setBrush(palette().color(QPalette::Base));
        for (const auto at : {lowest - curve.values.begin(), highest - curve.values.begin()})
            painter.drawEllipse(line[at], scaled(SPOT), scaled(SPOT));
    }
}

/** The names at the ends of the curves, moved apart where they would lie on each other. */
void MotionGraph::drawNames(QPainter &painter) const {
    const QFontMetricsF metrics(painter.font());
    struct Name {
        qsizetype curve;
        double y;
    };
    QList<Name> names;
    for (qsizetype i = 0; i < m_curves.size(); ++i)
        if (!m_curves[i].values.isEmpty())
            names << Name{i, heightOf(m_curves[i], m_curves[i].values.last())};
    std::ranges::stable_sort(names, {}, &Name::y);
    const double high = metrics.height(), least = high / 2, most = height() - high / 2;
    for (qsizetype i = 0; i < names.size(); ++i)
        names[i].y = std::max(names[i].y, i == 0 ? least : names[i - 1].y + high);
    for (qsizetype i = names.size() - 1; i >= 0; --i)
        names[i].y = std::min(names[i].y, i == names.size() - 1 ? most : names[i + 1].y - high);
    for (const auto &name : std::as_const(names)) {
        painter.setPen(penOf(name.curve).color());
        painter.drawText(QRectF(width() - m_names, name.y - high / 2, m_names, high), Qt::AlignLeft | Qt::AlignVCenter,
                         metrics.elidedText(m_curves[name.curve].name, Qt::ElideMiddle, m_names));
    }
}

QString MotionGraph::valuesNow() const {
    QStringList all;
    for (const auto &curve : m_curves) {
        if (curve.isBefore || curve.values.isEmpty())
            continue;
        const auto next = std::clamp<qsizetype>(std::ranges::lower_bound(curve.times, m_player.seconds()) - curve.times.begin(), 0, curve.values.size() - 1);
        const auto last = std::max<qsizetype>(next - 1, 0);
        const double step = curve.times[next] - curve.times[last];
        const double share = step > 0 ? std::clamp((m_player.seconds() - curve.times[last]) / step, 0.0, 1.0) : 1;
        all << tr("%1 %2", "a joint and its value").arg(curve.name, curve.unit.shown(std::lerp(curve.values[last], curve.values[next], share)));
    }
    return all.join(u", "_s);
}

void MotionGraph::paintEvent(QPaintEvent *) {
    if (m_curves.isEmpty())
        return;
    const double ratio = devicePixelRatioF();
    const auto fine = smallFont(font());
    if (m_drawn.isNull() || m_drawn.devicePixelRatio() != ratio) {
        m_drawn = QPixmap((QSizeF(size()) * ratio).toSize());
        m_drawn.setDevicePixelRatio(ratio);
        m_drawn.fill(Qt::transparent);
        QPainter painter(&m_drawn);
        painter.setRenderHint(QPainter::Antialiasing);
        auto measured = fine;
        measured.setPixelSize(QFontInfo(fine).pixelSize()); // points are larger on a picture than in a window of some systems
        painter.setFont(measured);
        if (height() >= scaled(LEAST)) {
            drawCurves(painter);
            drawNames(painter);
        }
    }
    QPainter painter(this);
    painter.drawPixmap(0, 0, m_drawn);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setFont(fine);
    const double x = placeOf(m_player.seconds());
    painter.setPen(QPen(palette().color(QPalette::Highlight), scaled(1.5)));
    painter.drawLine(QPointF(x, scaled(TOP) - scaled(4)), QPointF(x, height()));
    // What the first curve has at this moment; the others are read out by the scrubber and in the lines above.
    const auto first = std::ranges::find_if(m_curves, [](const auto &curve) { return !curve.isBefore; });
    auto words = secondsText(m_player.seconds());
    if (first != m_curves.end() && std::ranges::count(m_curves, false, &MotionCurve::isBefore) == 1)
        words += u" · "_s + valuesNow().mid(first->name.size() + 1);
    const QFontMetricsF metrics(fine);
    const double wide = metrics.horizontalAdvance(words) + scaled(12.0);
    const QRectF box(std::clamp(x - wide / 2, 0.0, std::max(0.0, width() - wide)), 1, wide, metrics.height() + scaled(2.0));
    painter.setBrush(palette().color(QPalette::Highlight));
    painter.drawRoundedRect(box, scaled(3.0), scaled(3.0));
    painter.setPen(palette().color(QPalette::HighlightedText));
    painter.drawText(box, Qt::AlignCenter, words);
}

void MotionGraph::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    measure();
}

void MotionGraph::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange)
        measure();
    else if (event->type() == QEvent::PaletteChange)
        redraw();
}

void MotionGraph::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton)
        m_player.seek(momentAt(event->position().x()));
}

void MotionGraph::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton)
        m_player.seek(momentAt(event->position().x()));
}

MotionScrubber::MotionScrubber(MotionPlayer &player, MotionGraph &graph, QWidget *parent) : QWidget(parent), m_player(player), m_graph(graph) {
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    whenScaled(*this, [this] { updateGeometry(); });
    connect(&player, &MotionPlayer::moved, this, qOverload<>(&QWidget::update));
    connect(&graph, &MotionGraph::scaleChanged, this, qOverload<>(&QWidget::update));
}

QSize MotionScrubber::sizeHint() const { return {scaled(480), scaled(36)}; }
QSize MotionScrubber::minimumSizeHint() const { return {scaled(240), scaled(18)}; }

void MotionScrubber::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto fine = smallFont(font());
    painter.setFont(fine);
    const QFontMetricsF metrics(fine);
    const double left = m_graph.placeOf(0), right = m_graph.placeOf(m_player.length()), y = scaled(9), now = m_graph.placeOf(m_player.seconds());
    const auto accent = palette().color(QPalette::Highlight);
    painter.setPen(QPen(palette().color(QPalette::Mid), scaled(4.0), Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(left, y), QPointF(right, y));
    painter.setPen(QPen(accent, scaled(4.0), Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(left, y), QPointF(now, y));
    painter.setPen(QPen(palette().color(QPalette::Window), scaled(1.5)));
    painter.setBrush(accent);
    painter.drawEllipse(QPointF(now, y), scaled(7.0), scaled(7.0));
    painter.setPen(palette().color(QPalette::WindowText));
    if (m_player.length() > 0 && height() >= scaled(30)) {
        const double step = stepFor(m_player.length(), (right - left) / scaled(70.0));
        for (double time = 0; time <= m_player.length() * (1 + 1e-9); time += step) {
            const double x = m_graph.placeOf(time), wide = scaled(70.0);
            painter.drawText(QRectF(x - wide / 2, scaled(18.0), wide, metrics.height()), Qt::AlignHCenter | Qt::AlignTop, tr("%1 s", "seconds").arg(onScale(time, step)));
        }
    }
    if (hasFocus()) {
        painter.setPen(QPen(accent, scaled(1.5)));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), scaled(4.0), scaled(4.0));
    }
}

void MotionScrubber::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton)
        m_player.seek(m_graph.momentAt(event->position().x()));
}

void MotionScrubber::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton)
        m_player.seek(m_graph.momentAt(event->position().x()));
}

// trace: SCR-MOTION-01.A1
void MotionScrubber::keyPressEvent(QKeyEvent *event) {
    if (m_player.use(event->key()))
        tell();
    else
        QWidget::keyPressEvent(event);
}

QString MotionScrubber::spoken() const {
    const auto time = secondsText(m_player.seconds()), values = m_graph.valuesNow();
    return values.isEmpty() ? time : u"%1, %2"_s.arg(time, values);
}

void MotionScrubber::tell() {
    const auto words = spoken();
    setAccessibleDescription(words);
    QAccessibleAnnouncementEvent event(this, words);
    QAccessible::updateAccessibility(&event);
}
