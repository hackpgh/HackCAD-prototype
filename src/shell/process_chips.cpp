#include "process_chips.h"

#include "interface_scale.h"
#include "theme.h"

#include <QFontMetrics>
#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>
#include <QStyle>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {

constexpr double BOX = 14; ///< The side of a picture as it is drawn.
constexpr int ICON = 12, BESIDE = 5, BETWEEN = 3, ABOVE = 2; ///< In a chip at 100 %.
constexpr double READABLE = 4.6; ///< The contrast of a word with its ground, a little over the least that can be read (4.5).

double lightOf(const QColor &colour) {
    const auto part = [](double value) { return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4); };
    return 0.2126 * part(colour.redF()) + 0.7152 * part(colour.greenF()) + 0.0722 * part(colour.blueF());
}

double contrastOf(const QColor &one, const QColor &other) {
    const auto [low, high] = std::minmax({lightOf(one), lightOf(other)});
    return (high + 0.05) / (low + 0.05);
}

/** A cube, seen from a corner. */
void drawPrint(QPainter &painter) {
    painter.drawPolygon(QPolygonF{{7, 1.5}, {12, 4.2}, {12, 9.8}, {7, 12.5}, {2, 9.8}, {2, 4.2}});
    painter.drawPolyline(QPolygonF{{2, 4.2}, {7, 7}, {12, 4.2}});
    painter.drawLine(QPointF(7, 7), QPointF(7, 12.5));
}

/** A hand saw. */
void drawCut(QPainter &painter, const QColor &colour) {
    painter.drawPolyline(QPolygonF{{5, 4}, {13, 6.5}, {13, 8.5}, {11.8, 7.7}, {11, 9.3}, {9.8, 8.1}, {9, 9.7}, {7.8, 8.5}, {7, 10.1}, {5, 9.5}});
    painter.setBrush(colour);
    painter.drawRoundedRect(QRectF(1.5, 3.2, 3.5, 7), 1.2, 1.2);
}

/** A flash. */
void drawLaser(QPainter &painter, const QColor &colour) {
    painter.setBrush(colour);
    painter.drawPolygon(QPolygonF{{8.5, 1.5}, {3.5, 8}, {6.6, 8}, {5.5, 12.5}, {10.5, 6}, {7.4, 6}});
}

/** A gear. */
void drawCnc(QPainter &painter) {
    constexpr int TEETH = 8;
    painter.drawEllipse(QPointF(7, 7), 3.6, 3.6);
    painter.drawEllipse(QPointF(7, 7), 1.2, 1.2);
    for (int i = 0; i < TEETH; ++i) {
        const double angle = 2 * std::numbers::pi * i / TEETH;
        const QPointF way(std::cos(angle), std::sin(angle));
        painter.drawLine(QPointF(7, 7) + way * 3.8, QPointF(7, 7) + way * 5.6);
    }
}

/** Layers of a mould. */
void drawCast(QPainter &painter) {
    painter.drawPolygon(QPolygonF{{7, 1.8}, {12.5, 4.6}, {7, 7.4}, {1.5, 4.6}});
    painter.drawPolyline(QPolygonF{{1.5, 7.2}, {7, 10}, {12.5, 7.2}});
    painter.drawPolyline(QPolygonF{{1.5, 9.8}, {7, 12.6}, {12.5, 9.8}});
}

/** A shopping cart. */
void drawBought(QPainter &painter, const QColor &colour) {
    painter.drawPolyline(QPolygonF{{1, 2.5}, {3, 2.5}, {4.6, 9}, {11.5, 9}, {12.7, 4.5}, {3.5, 4.5}});
    painter.setBrush(colour);
    painter.drawEllipse(QPointF(5.6, 11.6), 0.9, 0.9);
    painter.drawEllipse(QPointF(10.6, 11.6), 0.9, 0.9);
}

/** A padlock. */
void drawRef(QPainter &painter, const QColor &colour) {
    painter.drawArc(QRectF(4, 1.8, 6, 7), 0, 180 * 16);
    painter.setBrush(colour);
    painter.drawRoundedRect(QRectF(2.5, 6, 9, 6.5), 1.2, 1.2);
}

/** Draws the picture of a process from the corner `at`, `side` wide. */
void drawPicture(QPainter &painter, const QString &process, const QPointF &at, double side, const QColor &colour) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(at);
    painter.scale(side / BOX, side / BOX);
    painter.setPen(QPen(colour, 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    if (process == QLatin1String("print"))
        drawPrint(painter);
    else if (process == QLatin1String("cut"))
        drawCut(painter, colour);
    else if (process == QLatin1String("laser"))
        drawLaser(painter, colour);
    else if (process == QLatin1String("cnc"))
        drawCnc(painter);
    else if (process == QLatin1String("cast"))
        drawCast(painter);
    else if (process == QLatin1String("bought"))
        drawBought(painter, colour);
    else if (process == QLatin1String("ref"))
        drawRef(painter, colour);
    painter.restore();
}

} // namespace

const QStringList &processNames() {
    static const QStringList names{QStringLiteral("print"), QStringLiteral("cut"),    QStringLiteral("laser"), QStringLiteral("cnc"),
                                   QStringLiteral("cast"),  QStringLiteral("bought"), QStringLiteral("ref")};
    return names;
}

QString processWord(const QString &process) {
    const QHash<QString, QString> words{{QStringLiteral("print"), ProcessChip::tr("print")}, {QStringLiteral("cut"), ProcessChip::tr("cut")},
                                        {QStringLiteral("laser"), ProcessChip::tr("laser")}, {QStringLiteral("cnc"), ProcessChip::tr("CNC")},
                                        {QStringLiteral("cast"), ProcessChip::tr("cast")},   {QStringLiteral("bought"), ProcessChip::tr("bought")},
                                        {QStringLiteral("ref"), ProcessChip::tr("ref")}};
    return words.value(process);
}

QString processLine(const QString &process) {
    const QHash<QString, QString> lines{{QStringLiteral("print"), ProcessChip::tr("3D printed")},
                                        {QStringLiteral("cut"), ProcessChip::tr("Cut from stock in the wood shop")},
                                        {QStringLiteral("laser"), ProcessChip::tr("Laser cut or engraved from sheet")},
                                        {QStringLiteral("cnc"), ProcessChip::tr("Machined on a CNC")},
                                        {QStringLiteral("cast"), ProcessChip::tr("Cast from a pattern, then machined")},
                                        {QStringLiteral("bought"), ProcessChip::tr("A library part you buy")},
                                        {QStringLiteral("ref"), ProcessChip::tr("Reference only: checked, never made")}};
    return lines.value(process);
}

QString processGroup(const QString &process) {
    const QHash<QString, QString> names{{QStringLiteral("print"), ProcessChip::tr("3D print")}, {QStringLiteral("cut"), ProcessChip::tr("Cut")},
                                        {QStringLiteral("laser"), ProcessChip::tr("Laser")},    {QStringLiteral("cnc"), ProcessChip::tr("CNC")},
                                        {QStringLiteral("cast"), ProcessChip::tr("Cast")},
                                        {QStringLiteral("electronics"), ProcessChip::tr("Electronics")}};
    return names.value(process);
}

QColor processColour(const QString &process, const QPalette &palette) {
    static const QHash<QString, QColor> hues{{QStringLiteral("print"), QColor(0x3578d8)}, {QStringLiteral("cut"), QColor(0xb47a00)},
                                             {QStringLiteral("laser"), QColor(0xe0444a)}, {QStringLiteral("cnc"), QColor(0xe0590c)},
                                             {QStringLiteral("cast"), QColor(0x6f839c)},  {QStringLiteral("bought"), QColor(0xd0479a)},
                                             {QStringLiteral("ref"), QColor(0x868e96)}};
    const auto window = palette.color(QPalette::Window), base = palette.color(QPalette::Base);
    if (window == QColor(Qt::black)) // high contrast has no colours that say something
        return palette.color(QPalette::Text);
    const auto hue = hues.value(process, palette.color(QPalette::Text));
    const bool isDark = window.lightness() < 128;
    auto colour = hue;
    for (double light = hue.lightnessF(); std::min(contrastOf(colour, window), contrastOf(colour, base)) < READABLE && light > 0 && light < 1;) {
        light += isDark ? 0.01 : -0.01;
        colour = QColor::fromHslF(std::max(0.0F, hue.hslHueF()), hue.hslSaturationF(), std::clamp(float(light), 0.0F, 1.0F));
    }
    return colour;
}

QIcon processIcon(const QString &process, const QWidget &shownOn) {
    QPixmap picture(scaled(QSize(int(BOX), int(BOX))) * shownOn.devicePixelRatio());
    picture.setDevicePixelRatio(shownOn.devicePixelRatio());
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    drawPicture(painter, process, {0, 0}, scaled(BOX), processColour(process, shownOn.palette()));
    painter.end();
    return QIcon(picture);
}

ProcessChip::ProcessChip(QWidget *parent) : QToolButton(parent) {
    setObjectName(QStringLiteral("processChip"));
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
}

void ProcessChip::showProcess(const QString &body, const QString &process) {
    m_body = body;
    m_process = process;
    setText(processWord(process));
    setAccessibleName(tr("Process: %1").arg(processWord(process)));
    setToolTip(tr("%1. Click to change how it is made.").arg(processLine(process)));
    updateGeometry();
    update();
}

QSize ProcessChip::sizeHint() const {
    const QFontMetrics letters(smallFont(font()));
    return {scaled(2 * BESIDE + ICON + BETWEEN) + letters.horizontalAdvance(text()), std::max(scaled(ICON), letters.height()) + scaled(2 * ABOVE)};
}

void ProcessChip::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto colour = processColour(m_process, palette());
    const bool isHeld = hasFocus() || isDown() || underMouse();
    const double line = scaled(isHeld ? 1.8 : 1.0), corner = scaled(4.0);
    painter.setPen(QPen(hasFocus() ? palette().color(QPalette::Highlight) : colour, line));
    painter.setBrush(palette().color(QPalette::Base)); // so that the word can be read on a selected row too
    painter.drawRoundedRect(QRectF(rect()).adjusted(line / 2, line / 2, -line / 2, -line / 2), corner, corner);
    const double side = scaled(double(ICON));
    const bool mirrors = layoutDirection() == Qt::RightToLeft;
    const double left = mirrors ? width() - scaled(double(BESIDE)) - side : scaled(double(BESIDE));
    drawPicture(painter, m_process, {left, (height() - side) / 2}, side, colour);
    painter.setPen(colour);
    painter.setFont(smallFont(font()));
    const int words = scaled(BESIDE + ICON + BETWEEN);
    painter.drawText(rect().adjusted(mirrors ? 0 : words, 0, mirrors ? -words : 0, 0), Qt::AlignVCenter | (mirrors ? Qt::AlignRight : Qt::AlignLeft), text());
}
