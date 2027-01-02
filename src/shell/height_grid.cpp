#include "height_grid.h"

#include "interface_scale.h"
#include "theme.h"

#include <QJsonArray>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace {

constexpr double EDGE = 24, DOT = 5, NEAR = 18; ///< In pixels at normal scale: the margin, a point, and how near a click has to be.
constexpr double FLAT = 0.01;                   ///< In mm: less than that between lowest and highest is no slope to colour.

QRectF boxOf(const QJsonValue &value) {
    const auto all = value.toArray();
    return all.size() == 4 ? QRectF(QPointF(all[0].toDouble(), all[1].toDouble()), QPointF(all[2].toDouble(), all[3].toDouble())) : QRectF();
}

/** From blue for the lowest over grey to orange for the highest: also different for who sees no red or green. */
QColor colourOf(double part) {
    const QColor low(0x2b, 0x6c, 0xb0), middle(0xa0, 0xa0, 0xa0), high(0xd9, 0x6c, 0x0c);
    const auto &from = part < 0.5 ? low : middle, &to = part < 0.5 ? middle : high;
    const double way = part < 0.5 ? part * 2 : part * 2 - 1;
    const auto mix = [way](int a, int b) { return int(std::lround(a + (b - a) * way)); };
    return {mix(from.red(), to.red()), mix(from.green(), to.green()), mix(from.blue(), to.blue())};
}

} // namespace

HeightGrid::HeightGrid(QWidget *parent) : QWidget(parent) { setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding); }

QSize HeightGrid::sizeHint() const { return scaled(QSize(420, 320)); }
QSize HeightGrid::minimumSizeHint() const { return scaled(QSize(260, 200)); }

void HeightGrid::showMap(const QJsonObject &map) {
    m_map = map;
    update();
}

void HeightGrid::setPoint(int point) {
    m_point = point;
    update();
}

void HeightGrid::setInches(bool isInches) {
    m_isInches = isInches;
    update();
}

QRectF HeightGrid::extent() const { return boxOf(m_map["blank"_L1]).united(boxOf(m_map["area"_L1])); }

QPointF HeightGrid::onScreen(double x, double y) const {
    const auto all = extent();
    const double edge = scaled(EDGE), wide = std::max(1.0, all.width()), high = std::max(1.0, all.height());
    const double factor = std::max(0.01, std::min((width() - 2 * edge) / wide, (height() - 2 * edge) / high));
    return {width() / 2.0 + (x - all.center().x()) * factor, height() / 2.0 - (y - all.center().y()) * factor};
}

// trace: DLG-CAM-06.E1, DLG-CAM-06.E5
void HeightGrid::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto &colours = palette();
    const auto outline = [&](const QRectF &box) { return QRectF(onScreen(box.left(), box.bottom()), onScreen(box.right(), box.top())); };
    if (const auto blank = boxOf(m_map["blank"_L1]); !blank.isEmpty()) {
        painter.setPen(QPen(colours.color(QPalette::Mid), scaled(1.5)));
        painter.setBrush(colours.color(QPalette::Base));
        painter.drawRect(outline(blank));
    }
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(colours.color(QPalette::Mid), scaled(1.0)));
    const auto ways = m_map["ways"_L1].toArray();
    for (const auto &way : ways) {
        const auto numbers = way.toArray();
        QPolygonF line;
        for (qsizetype i = 0; i + 1 < numbers.size(); i += 2)
            line << onScreen(numbers[i].toDouble(), numbers[i + 1].toDouble());
        painter.drawPolyline(line);
    }
    const auto points = m_map["points"_L1].toArray();
    if (points.isEmpty())
        return;
    painter.setPen(QPen(colours.color(QPalette::PlaceholderText), scaled(1.0), Qt::DashLine));
    painter.drawRect(outline(boxOf(m_map["area"_L1])));
    const auto heightAt = [&](const QString &key) { const int at = m_map[key].toInt(); return at > 0 ? points.at(at - 1)["height"_L1].toDouble() : 0; };
    const double lowest = heightAt(u"lowest"_s), highest = heightAt(u"highest"_s);
    // The heights are shown where there is room for them; the table has them all.
    const int columns = std::max(2, m_map["columns"_L1].toInt()), rows = std::max(2, m_map["rows"_L1].toInt());
    const auto area = outline(boxOf(m_map["area"_L1]));
    painter.setFont(smallFont(font()));
    const auto words = painter.fontMetrics();
    const bool hasRoom = area.width() / (columns - 1) > words.horizontalAdvance(m_isInches ? u"00: +0.000"_s : u"00: +0.00"_s) + scaled(6.0) && area.height() / (rows - 1) > words.height() + 2 * scaled(DOT);
    const bool hasNumbers = area.width() / (columns - 1) > words.horizontalAdvance(u"000"_s) + scaled(4.0) && area.height() / (rows - 1) > words.height() + scaled(DOT);
    for (const auto &value : points) {
        const auto one = value.toObject();
        const int number = one["point"_L1].toInt();
        const auto at = onScreen(one["x"_L1].toDouble(), one["y"_L1].toDouble());
        const bool isMeasured = one.contains("height"_L1);
        const double height = one["height"_L1].toDouble();
        if (number == m_point) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(colours.color(QPalette::Highlight), scaled(2.0)));
            painter.drawEllipse(at, scaled(DOT + 4), scaled(DOT + 4));
        }
        painter.setPen(QPen(one.contains("hindered"_L1) || one.contains("doubtful"_L1) ? wrongColour(colours) : colours.color(QPalette::Text), scaled(1.0)));
        painter.setBrush(isMeasured ? QBrush(colourOf(highest - lowest > FLAT ? (height - lowest) / (highest - lowest) : 0.5)) : QBrush(Qt::NoBrush));
        painter.drawEllipse(at, scaled(DOT), scaled(DOT));
        if (!hasNumbers && number != m_point)
            continue;
        const auto text = hasRoom && isMeasured ? tr("%1: %2", "the number of a point, and its height").arg(number).arg((height > 0 ? u"+"_s : QString()) + QLocale().toString(m_isInches ? height / 25.4 : height, 'f', m_isInches ? 3 : 2)) : QString::number(number);
        const QRectF room(at.x() - words.horizontalAdvance(text) / 2.0 - 2, at.y() - scaled(DOT + 3) - words.height(), words.horizontalAdvance(text) + 4, words.height());
        painter.fillRect(room, colours.color(QPalette::Base));
        painter.setPen(colours.color(QPalette::Text));
        painter.drawText(room, Qt::AlignCenter, text);
    }
}

void HeightGrid::mousePressEvent(QMouseEvent *event) {
    const auto points = m_map["points"_L1].toArray();
    int nearest = 0;
    double least = scaled(NEAR);
    for (const auto &one : points) {
        const double away = QLineF(event->position(), onScreen(one["x"_L1].toDouble(), one["y"_L1].toDouble())).length();
        if (away < least) {
            least = away;
            nearest = one["point"_L1].toInt();
        }
    }
    if (nearest > 0)
        emit chosen(nearest);
}
