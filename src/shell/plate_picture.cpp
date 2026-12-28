#include "plate_picture.h"

#include "interface_scale.h"
#include "theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <numbers>

using Qt::StringLiterals::operator""_s;

namespace {

// In units of the desktop at 100 %.
constexpr int WIDTH = 400, HEIGHT = 336;
constexpr double AROUND = 38; ///< Room for the measures beside the plate.
constexpr double SIDE = 52;   ///< Room for the plate from the side, below it.
constexpr double TICK = 5;    ///< Half as long as the stroke at the end of a measure.

// Usual sizes in mm, drawn in dashes until the real ones are measured.
constexpr double DIAMETER = 152, PLATE_WIDTH = 235, PLATE_HEIGHT = 298, CORNER = 19, THICKNESS = 6, HOLE = 5, OPENING = 32;

double either(double measured, double usual) { return measured > 0 ? measured : usual; }

/** Draws one picture: the painter, the colours and what belongs to every measure. */
class Drawer {
public:
    Drawer(QPainter &painter, const PlatePicture &widget)
        : m_painter(painter), m_plate(widget.shown()), m_palette(widget.palette()), m_line(m_palette.color(QPalette::Text)) {
        m_badge = std::max(9.0 * interfaceScale(), widget.fontMetrics().height() * 0.62);
    }

    void draw(const QSizeF &size);

private:
    QPen pen(bool isKnown, double width = 1.5) const {
        QPen pen(isKnown ? m_line : m_palette.color(QPalette::PlaceholderText), scaled(width));
        if (!isKnown)
            pen.setDashPattern({4, 3});
        return pen;
    }
    bool isNext(const QString &measure) const { return m_plate.next == measure; }
    void badge(const QPointF &at, const QString &measure);
    void measure(const QPointF &from, const QPointF &to, const QString &name, double along = 0.5);
    void plate();
    void side(double top, double middle);
    void holes();
    void centre();
    QPointF at(const QPointF &point) const { return m_middle + QPointF(point.x(), -point.y()) * m_scale; } // up is up
    QList<PlatePicture::Hole> shownHoles(double across) const;

    QPainter &m_painter;
    const PlatePicture::Shown &m_plate;
    const QPalette &m_palette;
    QColor m_line;
    double m_badge = 0;
    double m_width = 0, m_height = 0, m_scale = 1;
    QPointF m_middle;
};

/** The holes there are, or where the usual ones would be. */
QList<PlatePicture::Hole> Drawer::shownHoles(double across) const {
    if (!m_plate.holes.isEmpty() || m_plate.byPlace)
        return m_plate.holes;
    const double radius = m_plate.circle > 0 ? m_plate.circle / 2 : across * 0.42;
    QList<PlatePicture::Hole> holes;
    for (int i = 0; i < m_plate.count; ++i) {
        const double angle = (0.5 + (m_plate.count % 2 == 0 ? 1.0 / m_plate.count : 0) + 2.0 * i / m_plate.count) * std::numbers::pi;
        holes.append({.at = QPointF(std::cos(angle), std::sin(angle)) * radius});
    }
    return holes;
}

void Drawer::draw(const QSizeF &size) {
    m_width = m_plate.round ? either(m_plate.diameter, DIAMETER) : either(m_plate.width, PLATE_WIDTH);
    m_height = m_plate.round ? m_width : either(m_plate.height, PLATE_HEIGHT);
    double x = m_width / 2, y = m_height / 2; // a hole outside the plate is seen too
    for (const auto &hole : m_plate.holes) {
        x = std::max(x, std::abs(hole.at.x()) + m_plate.hole / 2);
        y = std::max(y, std::abs(hole.at.y()) + m_plate.hole / 2);
    }
    const double around = scaled(AROUND), below = scaled(SIDE);
    m_scale = std::min((size.width() - 2 * around) / (2 * x), (size.height() - 1.5 * around - below) / (2 * y));
    m_middle = {size.width() / 2, around + y * m_scale};
    plate();
    centre();
    holes();
    side(m_middle.y() + y * m_scale + around / 2, size.width() / 2);
}

/** The number of a measure in a ring; filled with a second ring when it is the next one, so that it is not the colour alone. */
void Drawer::badge(const QPointF &at, const QString &measure) {
    const bool next = isNext(measure);
    m_painter.setPen(QPen(next ? m_palette.color(QPalette::Highlight) : m_line, scaled(1.2)));
    m_painter.setBrush(m_palette.color(next ? QPalette::Highlight : QPalette::Base));
    m_painter.drawEllipse(at, m_badge, m_badge);
    if (next) {
        m_painter.setBrush(Qt::NoBrush);
        m_painter.drawEllipse(at, m_badge + scaled(3.0), m_badge + scaled(3.0));
    }
    m_painter.setPen(m_palette.color(next ? QPalette::HighlightedText : QPalette::Text));
    const QRectF box(at - QPointF(m_badge, m_badge), QSizeF(2 * m_badge, 2 * m_badge));
    m_painter.drawText(box, Qt::AlignCenter, QString::number(PlatePicture::numberOf(measure, m_plate.round)));
}

/** A measure between two points, with strokes at its ends and its number on it. */
void Drawer::measure(const QPointF &from, const QPointF &to, const QString &name, double along) {
    const auto way = to - from;
    const double length = std::hypot(way.x(), way.y());
    const bool next = isNext(name);
    m_painter.setPen(QPen(next ? m_palette.color(QPalette::Highlight) : m_line, scaled(next ? 2.5 : 1.0)));
    m_painter.drawLine(from, to);
    if (length > 0) {
        const auto tick = QPointF(-way.y(), way.x()) / length * scaled(TICK);
        m_painter.drawLine(from - tick, from + tick);
        m_painter.drawLine(to - tick, to + tick);
    }
    badge(from + way * along, name);
}

void Drawer::plate() {
    const QRectF box(m_middle - QPointF(m_width, m_height) * m_scale / 2, QSizeF(m_width, m_height) * m_scale);
    const double away = scaled(AROUND) * 0.55;
    m_painter.setBrush(m_palette.color(QPalette::AlternateBase));
    if (m_plate.round) {
        m_painter.setPen(pen(m_plate.diameter > 0));
        m_painter.drawEllipse(box);
        measure({box.left(), box.top() - away}, {box.right(), box.top() - away}, u"diameter"_s);
        return;
    }
    const double radius = std::min(m_plate.corner < 0 ? CORNER : m_plate.corner, std::min(m_width, m_height) / 2) * m_scale;
    m_painter.setPen(pen(m_plate.width > 0 && m_plate.height > 0 && m_plate.corner >= 0));
    m_painter.drawRoundedRect(box, radius, radius);
    measure({box.left(), box.top() - away}, {box.right(), box.top() - away}, u"width"_s);
    measure({box.left() - away, box.bottom()}, {box.left() - away, box.top()}, u"height"_s);
    const auto corner = box.topRight() + QPointF(-radius, radius) * (1 - std::numbers::sqrt2 / 2);
    const auto outside = box.topRight() + QPointF(away, -away * 0.2);
    m_painter.setPen(QPen(isNext(u"corner"_s) ? m_palette.color(QPalette::Highlight) : m_line, scaled(1.0)));
    m_painter.drawLine(corner, outside);
    badge(outside, u"corner"_s);
}

void Drawer::centre() {
    const bool isKnown = m_plate.opening > 0;
    const double radius = either(m_plate.opening, std::min(OPENING, m_width / 4)) * m_scale / 2;
    m_painter.setPen(pen(isKnown, isKnown ? 1.5 : 1.0));
    m_painter.setBrush(isKnown ? QBrush(m_palette.color(QPalette::Base)) : QBrush(Qt::NoBrush));
    m_painter.drawEllipse(m_middle, radius, radius);
    // below the opening, as the bolt circle goes through the middle
    const auto outside = m_middle + QPointF(0, radius + m_badge * 1.6);
    m_painter.setPen(QPen(m_line, scaled(1.0)));
    m_painter.drawLine(m_middle + QPointF(0, radius), outside);
    badge(outside, u"opening"_s);
}

void Drawer::holes() {
    const auto holes = shownHoles(std::min(m_width, m_height));
    const bool placed = !m_plate.holes.isEmpty();
    const double radius = std::max(either(m_plate.hole, HOLE) * m_scale / 2, scaled(2.0));
    if (!m_plate.byPlace && !holes.isEmpty()) {
        const double circle = std::hypot(holes.front().at.x(), holes.front().at.y()) * m_scale;
        QPen axis(m_line, scaled(1.0));
        axis.setDashPattern({9, 3, 2, 3});
        m_painter.setPen(axis);
        m_painter.setBrush(Qt::NoBrush);
        m_painter.drawEllipse(m_middle, circle, circle);
    }
    for (const auto &hole : holes) {
        auto edge = pen(placed && m_plate.hole > 0);
        if (hole.outside)
            edge = QPen(wrongColour(m_palette), scaled(3.0));
        m_painter.setPen(edge);
        m_painter.setBrush(m_palette.color(QPalette::Base));
        m_painter.drawEllipse(at(hole.at), radius, radius);
        if (hole.outside) { // crossed out too, so that it is not the colour alone
            const QPointF up(radius, radius), down(radius, -radius);
            m_painter.drawLine(at(hole.at) - up, at(hole.at) + up);
            m_painter.drawLine(at(hole.at) - down, at(hole.at) + down);
        }
    }
    if (!holes.isEmpty()) { // the size of the first hole, its number beside it towards the middle
        const auto first = at(holes.front().at);
        const auto away = first.x() > m_middle.x() ? -1.0 : 1.0;
        const auto beside = first + QPointF(away * (radius + m_badge * 2), 0);
        m_painter.setPen(QPen(isNext(u"hole"_s) ? m_palette.color(QPalette::Highlight) : m_line, scaled(1.0)));
        m_painter.drawLine(first + QPointF(away * radius, 0), beside);
        badge(beside, u"hole"_s);
    }
    if (m_plate.byPlace) {
        // the hole that is measured next, or the last one: from the middle along x, then along y
        const bool isDone = m_plate.nextHole <= 0;
        const auto place = isDone && !holes.isEmpty() ? holes.back().at : QPointF(m_width, m_height) * 0.35;
        const auto elbow = at({place.x(), 0});
        measure(m_middle, elbow, isNext(u"x"_s) ? u"x"_s : u"circle"_s, 0.6);
        measure(elbow, at(place), isNext(u"y"_s) ? u"y"_s : u"circle"_s, 0.6);
        return;
    }
    // Across two opposite holes; with an odd number from a hole through the middle to the other side of the circle.
    if (holes.isEmpty())
        return;
    const auto from = at(holes[holes.size() > 2 ? 1 : 0].at) - m_middle; // not the one that shows the size of the hole
    const double circle = std::hypot(from.x(), from.y());
    const auto reach = from * (m_plate.edgeToEdge && holes.size() % 2 == 0 && circle > 0 ? (circle + radius) / circle : 1);
    measure(m_middle + reach, m_middle - reach, u"circle"_s, 0.26);
}

/** The plate from the side, as thick as it is, but never thinner than a line. */
void Drawer::side(double top, double middle) {
    const double thick = std::clamp(either(m_plate.thickness, THICKNESS) * m_scale, scaled(3.0), scaled(24.0));
    const QRectF box(middle - m_width * m_scale / 2, top, m_width * m_scale, thick);
    m_painter.setPen(pen(m_plate.thickness > 0));
    m_painter.setBrush(m_palette.color(QPalette::AlternateBase));
    m_painter.drawRect(box);
    const double x = box.right() + scaled(9.0);
    m_painter.setPen(QPen(isNext(u"thickness"_s) ? m_palette.color(QPalette::Highlight) : m_line, scaled(1.5)));
    m_painter.drawLine(QPointF(x, box.top()), QPointF(x, box.bottom()));
    badge({x + m_badge + scaled(6.0), box.center().y()}, u"thickness"_s);
}

} // namespace

PlatePicture::PlatePicture(QWidget *parent) : QWidget(parent) { setScaledFixedSize(*this, {WIDTH, HEIGHT}); }

QSize PlatePicture::sizeHint() const { return scaled(QSize(WIDTH, HEIGHT)); }

void PlatePicture::setPlate(const Shown &plate) {
    m_plate = plate;
    update();
}

int PlatePicture::numberOf(const QString &measure, bool round) {
    static const QStringList OF_ROUND{u"diameter"_s, u"thickness"_s, u"hole"_s, u"circle"_s, u"opening"_s};
    static const QStringList OF_RECTANGULAR{u"width"_s, u"height"_s, u"corner"_s, u"thickness"_s, u"hole"_s, u"circle"_s, u"opening"_s};
    const auto &order = round ? OF_ROUND : OF_RECTANGULAR;
    return int(order.indexOf(measure == u"x" || measure == u"y" ? u"circle"_s : measure)) + 1;
}

void PlatePicture::paintEvent(QPaintEvent * /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), palette().color(QPalette::Base));
    Drawer(painter, *this).draw(size());
    painter.setBrush(Qt::NoBrush);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(palette().color(QPalette::Mid));
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
}
