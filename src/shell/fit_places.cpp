#include "fit_places.h"

#include "drawing.h"
#include "interface_scale.h"
#include "place_beside.h"
#include "render_image.h"
#include "renderer.h"
#include "stock_cuts.h"
#include "theme.h"
#include "translations.h"
#include "viewport.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QImage>
#include <QJsonArray>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <tuple>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;
using render::Vec3;

namespace {

constexpr double STRIPE = 7; ///< The strip at the left edge of a row.

Vec3 vectorOf(const QJsonValue &value) { return {value[0].toDouble(), value[1].toDouble(), value[2].toDouble()}; }

/** The box of a place: its middle and half of each of its three sides. */
struct Block {
    Vec3 middle, u, v, w;
};

Block blockOf(const FitPlace &place) {
    const auto &its = place.block;
    const auto from = vectorOf(its["from"_L1]), to = vectorOf(its["to"_L1]);
    return {(from + to) * 0.5, vectorOf(its["u"_L1]) * (its["wide"_L1].toDouble() / 2), vectorOf(its["v"_L1]) * (its["high"_L1].toDouble() / 2),
            (to - from) * 0.5};
}

/** Lines at 45 degrees over a face with this middle and these halves of its sides. */
void hatch(std::vector<std::vector<Vec3>> &lines, const Vec3 &middle, const Vec3 &halfA, const Vec3 &halfB, double gap) {
    const double a = 2 * render::length(halfA), b = 2 * render::length(halfB);
    if (a <= 0 || b <= 0)
        return;
    const auto corner = middle - halfA - halfB, alongA = halfA * (2 / a), alongB = halfB * (2 / b);
    const auto at = [&](double x, double y) { return corner + alongA * x + alongB * y; };
    for (double sum = gap / 2; sum < a + b; sum += gap)
        lines.push_back({at(std::max(0.0, sum - b), std::min(sum, b)), at(std::min(sum, a), std::max(0.0, sum - a))});
}

QImage labelPicture(const FitPlace &place, const QColor &tint, double ratio) {
    const auto font = smallFont(QGuiApplication::font());
    const QFontMetricsF metrics(font);
    const double pad = scaled(5.0), sign = metrics.height() * 0.85;
    const QSizeF size(metrics.horizontalAdvance(place.what()) + sign + 3 * pad, metrics.height() + pad);
    QImage picture((size * ratio).toSize(), QImage::Format_RGBA8888_Premultiplied);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.scale(ratio, ratio);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto palette = QGuiApplication::palette();
    painter.setPen(QPen(tint, scaled(1.5)));
    painter.setBrush(palette.base().color());
    painter.drawRoundedRect(QRectF(QPointF(1, 1), size - QSizeF(2, 2)), pad, pad);
    const QRectF box(pad, (size.height() - sign) / 2, sign, sign);
    QPainterPath triangle(QPointF(box.center().x(), box.top()));
    triangle.lineTo(box.bottomRight());
    triangle.lineTo(box.bottomLeft());
    triangle.closeSubpath();
    painter.fillPath(triangle, tint);
    painter.setPen(QPen(palette.base().color(), sign / 9, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(box.center().x(), box.top() + sign * 0.38), QPointF(box.center().x(), box.top() + sign * 0.65));
    painter.drawPoint(QPointF(box.center().x(), box.top() + sign * 0.83));
    painter.setFont(font);
    painter.setPen(palette.text().color());
    painter.drawText(QRectF(box.right() + pad, 0, size.width(), size.height()), Qt::AlignVCenter | Qt::AlignLeft, place.what());
    painter.end();
    return picture;
}

} // namespace

QString FitPlace::what() const {
    return (overlaps ? QCoreApplication::translate("FitPlace", "Overlap %1") : QCoreApplication::translate("FitPlace", "Gap %1")).arg(size);
}

QString FitPlace::words() const {
    const auto where = joint.isEmpty() ? QCoreApplication::translate("FitPlace", "%1 and %2") : QCoreApplication::translate("FitPlace", "%2 in %1");
    return what() + u" · "_s + where.arg(firstName, secondName);
}

render::Bounds FitPlace::bounds() const {
    const auto box = blockOf(*this);
    const Vec3 half{std::abs(box.u.x) + std::abs(box.v.x) + std::abs(box.w.x), std::abs(box.u.y) + std::abs(box.v.y) + std::abs(box.w.y),
                    std::abs(box.u.z) + std::abs(box.v.z) + std::abs(box.w.z)};
    return {box.middle - half, box.middle + half};
}

bool FitPlace::isLike(const FitPlace &other) const {
    return overlaps == other.overlaps && first == other.first && second == other.second && joint == other.joint;
}

bool FitPlace::operator==(const FitPlace &other) const {
    return isLike(other) && firstName == other.firstName && secondName == other.secondName && size == other.size && exact == other.exact &&
           block == other.block && canFix == other.canFix && reason == other.reason;
}

QList<FitPlace> fitPlaces(const QJsonObject &answer) {
    QList<FitPlace> places;
    for (const auto &value : answer["places"_L1].toArray()) {
        const auto one = value.toObject();
        FitPlace place;
        place.overlaps = one["kind"_L1] == "overlap"_L1;
        place.first = one["first"_L1].toString();
        place.second = one["second"_L1].toString();
        place.firstName = one["firstName"_L1].toString();
        place.secondName = one["secondName"_L1].toString();
        place.joint = one["joint"_L1].toString();
        place.size = one["size"_L1]["text"_L1].toString();
        place.exact = one["size"_L1]["exact"_L1].toString();
        place.at = vectorOf(one["at"_L1]);
        place.block = one["block"_L1].toObject();
        place.canFix = one["fix"_L1].toBool();
        place.reason = one["reason"_L1].toString();
        places << place;
    }
    return places;
}

void FitMarks::show(const QList<FitPlace> &places) {
    m_places = places;
    m_labels.clear();
    QJsonArray gaps, overlaps;
    std::vector<std::vector<Vec3>> lines;
    for (const auto &place : places) {
        auto piece = place.block;
        piece.insert(u"adds"_s, true);
        (place.overlaps ? overlaps : gaps).append(piece);
        if (!place.overlaps)
            continue;
        const auto block = blockOf(place);
        const double longest = 2 * std::max({render::length(block.u), render::length(block.v), render::length(block.w)});
        const double gap = std::max(longest / 12, 0.5);
        for (const auto &[a, b, out] : {std::tuple{block.u, block.v, block.w}, std::tuple{block.v, block.w, block.u}, std::tuple{block.w, block.u, block.v}})
            for (const double side : {-1.0, 1.0})
                hatch(lines, block.middle + out * side, a, b, gap);
    }
    m_gaps = jointGhost(gaps);
    m_overlaps = jointGhost(overlaps);
    m_hatching.reset();
    if (lines.empty())
        return;
    render::Drawing drawing(render::Plane{});
    for (const auto &line : lines)
        drawing.line_in_space(line);
    m_hatching = drawing.body();
}

void FitMarks::draw(render::View &view, const ViewColours &colours, const Viewport &viewport) {
    if (m_places.isEmpty())
        return;
    const auto &amber = colours.ghostCheck, &red = colours.ghostFailed;
    addGhost(view, m_gaps, amber);
    addGhost(view, m_overlaps, red);
    if (m_hatching)
        view.layers.push_back({.body = m_hatching, .fill = {}, .line = {red.redF(), red.greenF(), red.blueF(), 1}, .width = 1, .over = true});
    const double ratio = viewport.devicePixelRatio();
    const auto count = std::min<qsizetype>(m_places.size(), LABELS);
    if (ratio != m_ratio || m_labels.empty()) {
        m_ratio = ratio;
        m_labels.clear();
        for (const auto &place : m_places.first(count))
            m_labels.push_back(renderImage(labelPicture(place, place.overlaps ? red : amber, ratio)));
    }
    const render::Size size{double(viewport.width()), double(viewport.height())};
    const auto over = lyingOver(viewport, ratio);
    for (qsizetype i = 0; i < count; ++i) {
        const auto seen = view.camera.project(m_places[i].at, size);
        if ((view.camera.perspective && seen.depth <= 0) || !isInside(seen.at, size))
            continue;
        const auto &label = m_labels[std::size_t(i)];
        std::vector<render::Vec2> places; // beside the place, so that its outline stays in sight
        const double away = scaled(26.0) * ratio + label->height;
        for (const double down : {-1.0, 1.0, -2.0, 2.0, -3.0, 3.0})
            places.push_back({seen.at.x * ratio, seen.at.y * ratio + down * away});
        addLabel(view, label, places, {size.width * ratio, size.height * ratio}, over);
    }
}

FitCard::FitCard(const FitPlace &place, QWidget *parent)
    : QFrame(parent), m_place(place), m_fix(new QPushButton(tr("Fix fit"))), m_show(new QPushButton(tr("Show"))) {
    setAccessibleName(place.words());
    setCursor(Qt::PointingHandCursor);
    auto *text = new QLabel(place.words());
    text->setWordWrap(true);
    showsWordsFrom(*text, WordsFrom::data);
    setToolTip(tr("Measured: %1").arg(place.exact));
    m_fix->setObjectName(u"fixFit"_s);
    m_fix->setAccessibleName(tr("Fix fit: %1").arg(place.words()));
    m_fix->setEnabled(place.canFix);
    m_fix->setToolTip(place.canFix ? tr("Changes the length of %1 so that the joint fits").arg(place.secondName) : place.reason);
    m_show->setObjectName(u"showFit"_s);
    m_show->setAccessibleName(tr("Show: %1").arg(place.words()));
    m_show->setToolTip(tr("Zooms the view to this place"));
    auto *column = new QVBoxLayout(this);
    setScaledSpacing(*column, 4);
    column->addWidget(text);
    if (!place.canFix && !place.reason.isEmpty()) { // in words too: a tip on a grey button is easily missed
        auto *why = new QLabel(place.reason);
        why->setObjectName(u"fitReason"_s);
        why->setWordWrap(true);
        whenScaled(*why, [why] { why->setFont(smallFont(QApplication::font(why))); });
        showsWordsFrom(*why, WordsFrom::core);
        column->addWidget(why);
    }
    auto *buttons = new QHBoxLayout;
    setScaledSpacing(*buttons, 6);
    buttons->addWidget(m_fix);
    buttons->addWidget(m_show);
    buttons->addStretch(1);
    column->addLayout(buttons);
    whenScaled(*this, [this] { layout()->setContentsMargins(scaled(6 + int(STRIPE)), scaled(6), scaled(6), scaled(6)); });
    connect(m_fix, &QPushButton::clicked, this, [this] { emit fixWanted(m_place); });
    connect(m_show, &QPushButton::clicked, this, [this] { emit showWanted(m_place); });
}

void FitCard::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto tint = m_place.overlaps ? wrongColour(palette()) : checkColour(palette());
    const QRectF frame = QRectF(rect()).adjusted(1, 1, -1, -1);
    QPainterPath shape;
    shape.addRoundedRect(frame, scaled(4.0), scaled(4.0));
    painter.save();
    painter.setClipPath(shape);
    const QRectF strip(frame.topLeft(), QSizeF(scaled(STRIPE), frame.height()));
    if (m_place.overlaps) {
        painter.setPen(QPen(tint, scaled(1.6)));
        for (double y = strip.top(); y < strip.bottom() + strip.width(); y += scaled(5.0))
            painter.drawLine(QPointF(strip.left(), y), QPointF(strip.right(), y - strip.width()));
    } else {
        painter.fillRect(strip, tint);
    }
    painter.restore();
    painter.setPen(QPen(tint, scaled(1.2)));
    painter.drawPath(shape);
}

void FitCard::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && rect().contains(event->position().toPoint()))
        emit showWanted(m_place);
}
