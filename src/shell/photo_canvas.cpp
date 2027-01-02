#include "photo_canvas.h"

#include "interface_scale.h"

#include <QFontMetricsF>
#include <QJsonArray>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

#include <algorithm>
#include <cmath>

using Qt::StringLiterals::operator""_s;
using Qt::StringLiterals::operator""_L1;

namespace {

constexpr int WIDTH = 620, HEIGHT = 440;             // at 100 %
constexpr int LEAST_WIDTH = 240, LEAST_HEIGHT = 200; // at 100 %
constexpr double HANDLE = 6;                         ///< Half the size of a handle.
constexpr int SHADE = 170;                           ///< Of the dark line below a light one, which shows on any photo.

QJsonObject written(const QPointF &point) { return {{u"x"_s, point.x()}, {u"y"_s, point.y()}}; }
QPointF pointIn(const QJsonValue &value) { return {value["x"_L1].toDouble(), value["y"_L1].toDouble()}; }

} // namespace

PhotoCanvas::PhotoCanvas(QWidget *parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    describe();
}

QString PhotoCanvas::emptyWords() { return tr("Take the photo from straight above, with a ruler beside the board."); }

QSize PhotoCanvas::sizeHint() const { return scaled(QSize(WIDTH, HEIGHT)); }
QSize PhotoCanvas::minimumSizeHint() const { return scaled(QSize(LEAST_WIDTH, LEAST_HEIGHT)); }

void PhotoCanvas::setPhoto(const QImage &photo) {
    m_photo = photo;
    m_dragged.reset();
    setTrace({});
    describe();
    fit();
}

void PhotoCanvas::setTool(Tool tool) {
    m_tool = tool;
    describe();
    update();
}

void PhotoCanvas::setUsualHole(double diameter) {
    if (m_holes.isEmpty())
        m_usualHole = diameter;
}

QJsonObject PhotoCanvas::trace() const {
    QJsonObject trace;
    if (hasRuler())
        trace.insert(u"ruler"_s, QJsonObject{{u"from"_s, written(*m_from)}, {u"to"_s, written(*m_to)}});
    QJsonArray corners, holes, ports;
    for (const auto &corner : m_corners)
        corners.append(written(corner));
    for (const auto &hole : m_holes)
        holes.append(QJsonObject{{u"at"_s, written(hole.at)}, {u"diameter"_s, hole.diameter}});
    for (const auto &port : m_ports)
        ports.append(QJsonObject{{u"from"_s, written(port.from)}, {u"to"_s, written(port.to)}});
    if (!corners.isEmpty())
        trace.insert(u"corners"_s, corners);
    if (!holes.isEmpty())
        trace.insert(u"holes"_s, holes);
    if (!ports.isEmpty())
        trace.insert(u"ports"_s, ports);
    return trace;
}

void PhotoCanvas::setTrace(const QJsonObject &trace) {
    m_from.reset();
    m_to.reset();
    if (const auto ruler = trace["ruler"_L1].toObject(); !ruler.isEmpty()) {
        m_from = pointIn(ruler["from"_L1]);
        m_to = pointIn(ruler["to"_L1]);
    }
    m_corners.clear();
    m_holes.clear();
    m_ports.clear();
    for (const auto &corner : trace["corners"_L1].toArray())
        m_corners.append(pointIn(corner));
    for (const auto &hole : trace["holes"_L1].toArray())
        m_holes.append({.at = pointIn(hole["at"_L1]), .diameter = hole["diameter"_L1].toDouble()});
    for (const auto &port : trace["ports"_L1].toArray())
        m_ports.append({.from = pointIn(port["from"_L1]), .to = pointIn(port["to"_L1])});
    choose({});
}

void PhotoCanvas::showMeasures(const QString &ruler, const QPolygonF &outline, const QString &length) {
    m_rulerWords = ruler;
    m_outline = outline;
    m_lengthWords = length;
    update();
}

// The view --------------------------------------------------------------------------------------------------------------------------

double PhotoCanvas::pixelsPerPhotoPixel() const {
    if (m_zoom > 0 || m_photo.isNull())
        return m_zoom > 0 ? m_zoom : 1;
    return std::min(double(width()) / m_photo.width(), double(height()) / m_photo.height());
}

QPointF PhotoCanvas::toView(const QPointF &photo) const { return (photo - m_middle) * pixelsPerPhotoPixel() + QPointF(width(), height()) / 2; }
QPointF PhotoCanvas::toPhoto(const QPointF &view) const { return (view - QPointF(width(), height()) / 2) / pixelsPerPhotoPixel() + m_middle; }

QPointF PhotoCanvas::clamped(const QPointF &photo) const {
    return {std::clamp(photo.x(), 0.0, double(m_photo.width())), std::clamp(photo.y(), 0.0, double(m_photo.height()))};
}

void PhotoCanvas::fit() {
    m_zoom = 0;
    m_middle = QPointF(m_photo.width(), m_photo.height()) / 2;
    update();
}

// Painting --------------------------------------------------------------------------------------------------------------------------

void PhotoCanvas::paintEvent(QPaintEvent * /*event*/) {
    QPainter painter(this);
    painter.fillRect(rect(), palette().color(QPalette::AlternateBase));
    if (m_photo.isNull()) {
        painter.setPen(palette().color(QPalette::WindowText));
        painter.drawText(rect().adjusted(scaled(16), 0, -scaled(16), 0), Qt::AlignCenter | Qt::TextWordWrap, emptyWords());
    } else {
        painter.setRenderHint(QPainter::SmoothPixmapTransform, pixelsPerPhotoPixel() < 3); // near enough, one sees the pixels
        painter.drawImage(QRectF(toView({0, 0}), toView(QPointF(m_photo.width(), m_photo.height()))), m_photo);
        paintTrace(painter);
    }
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setBrush(Qt::NoBrush); // the words on the photo leave theirs
    painter.setPen(hasFocus() ? QPen(palette().color(QPalette::Highlight), scaled(2)) : QPen(palette().color(QPalette::Mid)));
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
}

void PhotoCanvas::paintTrace(QPainter &painter) const {
    painter.setRenderHint(QPainter::Antialiasing);
    const auto twice = [&](const QColor &colour, Qt::PenStyle style, const auto &draw) { // a light line on a dark one
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(0, 0, 0, SHADE), scaled(3.5)));
        draw();
        painter.setPen(QPen(colour, scaled(1.5), style));
        draw();
    };
    const auto colourOf = [&](bool isChosen) { return isChosen ? palette().color(QPalette::Highlight).lighter(150) : QColor(Qt::white); };
    const auto isChosen = [this](Handle::Kind first, Handle::Kind second, int index) {
        return (m_chosen.kind == first || m_chosen.kind == second) && m_chosen.index == index;
    };
    const auto handle = [&](const QPointF &photo, bool isRound, bool chosen) { // open in the middle, as the edge below it counts
        const auto at = toView(photo);
        const double half = scaled(HANDLE);
        twice(colourOf(chosen), Qt::SolidLine, [&] {
            if (isRound)
                painter.drawEllipse(at, half, half);
            else
                painter.drawRect(QRectF(at.x() - half, at.y() - half, 2 * half, 2 * half));
        });
        painter.setPen(QPen(colourOf(chosen), 1));
        painter.drawPoint(at);
    };
    const auto toPolygon = [this](const QPolygonF &photo) {
        QPolygonF view;
        for (const auto &point : photo)
            view.append(toView(point));
        return view;
    };

    if (!m_outline.isEmpty())
        twice(colourOf(false), Qt::DashLine, [&] { painter.drawPolygon(toPolygon(m_outline)); });
    for (int i = 0; i < m_corners.size(); ++i)
        handle(m_corners[i], false, m_chosen == Handle{.kind = Handle::Corner, .index = i});
    for (int i = 0; i < m_holes.size(); ++i) {
        const double r = m_holes[i].diameter / 2 * pixelsPerPhotoPixel(), arm = std::min(r, scaled(4.0));
        const auto at = toView(m_holes[i].at);
        twice(colourOf(isChosen(Handle::HoleMiddle, Handle::HoleRim, i)), Qt::SolidLine, [&] {
            painter.drawEllipse(at, r, r);
            painter.drawLine(at - QPointF(arm, 0), at + QPointF(arm, 0));
            painter.drawLine(at - QPointF(0, arm), at + QPointF(0, arm));
        });
    }
    for (int i = 0; i < m_ports.size(); ++i) {
        const bool chosen = isChosen(Handle::WholePort, Handle::PortCorner, i);
        const auto box = QRectF(toView(m_ports[i].from), toView(m_ports[i].to)).normalized();
        twice(colourOf(chosen), Qt::SolidLine, [&] { painter.drawRect(box); });
        if (chosen)
            for (const auto &corner : {box.topLeft(), box.topRight(), box.bottomLeft(), box.bottomRight()})
                handle(toPhoto(corner), false, true);
    }
    if (m_from) {
        if (m_to)
            twice(colourOf(false), Qt::SolidLine, [&] { painter.drawLine(toView(*m_from), toView(*m_to)); });
        handle(*m_from, true, m_chosen.kind == Handle::RulerFrom);
        if (m_to)
            handle(*m_to, true, m_chosen.kind == Handle::RulerTo);
    }
    if (hasRuler())
        paintWords(painter, toView((*m_from + *m_to) / 2), m_rulerWords);
    if (m_outline.size() == 4) // from the front left corner around: the last two are those of the back
        paintWords(painter, toView((m_outline[2] + m_outline[3]) / 2), m_lengthWords);
}

/** Words on a plate of their own, over the photo. */
void PhotoCanvas::paintWords(QPainter &painter, const QPointF &middle, const QString &words) const {
    if (words.isEmpty())
        return;
    const QFontMetricsF letters(font());
    QRectF plate(0, 0, letters.horizontalAdvance(words) + scaled(10.0), letters.height() + scaled(4.0));
    plate.moveCenter(middle - QPointF(0, plate.height() / 2 + scaled(HANDLE)));
    painter.setPen(Qt::NoPen);
    painter.setBrush(palette().color(QPalette::Base));
    painter.drawRoundedRect(plate, scaled(3.0), scaled(3.0));
    painter.setPen(palette().color(QPalette::Text));
    painter.drawText(plate, Qt::AlignCenter, words);
}
