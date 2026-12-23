#include "plate_strip.h"

#include "interface_scale.h"
#include "theme.h"

#include <QHBoxLayout>
#include <QJsonValue>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <optional>

using namespace Qt::StringLiterals;

namespace {

constexpr double MARGIN = 8;     ///< Around the bed in the canvas, at 100 %.
constexpr int THUMBNAIL = 64;    ///< Width of a thumbnail, at 100 %.
constexpr int CANVAS_HEIGHT = 150; ///< The height of the chosen plate where there is room, at 100 %.
constexpr int CANVAS_LEAST = 30;   ///< Its least height, at 100 %: in a short window the view keeps room for its corner.

QString keyOf(const QJsonObject &item) { return item.value(u"body"_s).toString() + u'/' + QString::number(item.value(u"copy"_s).toInt()); }

QRectF fitted(const QRectF &into, QSizeF bed) {
    if (bed.width() <= 0 || bed.height() <= 0)
        return {};
    const double scale = std::min(into.width() / bed.width(), into.height() / bed.height());
    const QSizeF size(bed.width() * scale, bed.height() * scale);
    return {into.center() - QPointF(size.width() / 2, size.height() / 2), size};
}

} // namespace

PlateCanvas::PlateCanvas(QWidget *parent) : QWidget(parent) {
    whenScaled(*this, [this] {
        setMinimumHeight(scaled(CANVAS_LEAST));
        updateGeometry();
    });
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
}

QSize PlateCanvas::sizeHint() const { return {scaled(CANVAS_HEIGHT), scaled(CANVAS_HEIGHT)}; }

void PlateCanvas::showPlate(const QJsonObject &plate, QSizeF bed, const QHash<QString, QColor> &colours, bool dimmed) {
    m_plate = plate;
    m_bed = bed;
    m_colours = colours;
    m_dimmed = dimmed;
    m_dragged.clear();
    m_at.reset();
    update();
}

QRectF PlateCanvas::bedRect() const {
    const double margin = scaled(MARGIN);
    return fitted(QRectF(rect()).adjusted(margin, margin, -margin, -margin), m_bed);
}

double PlateCanvas::scale() const { return m_bed.width() > 0 ? bedRect().width() / m_bed.width() : 0; }

QPointF PlateCanvas::pointOf(QPointF onBed) const {
    const auto bed = bedRect();
    // The bed's y grows away from the front; the front edge is at the bottom.
    return {bed.left() + onBed.x() * scale(), bed.bottom() - onBed.y() * scale()};
}

void PlateCanvas::paintPlate(QPainter &painter, const QRectF &into, const QJsonObject &plate, QSizeF bed, const QHash<QString, QColor> &colours,
                             const QPalette &palette, const std::optional<QPointF> &moved, const QString &movedKey) {
    const auto area = fitted(into, bed);
    if (area.isEmpty())
        return;
    const double scale = area.width() / bed.width();
    painter.setPen(QPen(palette.color(QPalette::Mid), 1));
    painter.setBrush(palette.color(QPalette::Base));
    painter.drawRect(area);
    const double edge = plate.value(u"edge"_s).toDouble();
    if (edge > 0) {
        painter.setPen(QPen(palette.color(QPalette::Mid), 1, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(area.adjusted(edge * scale, edge * scale, -edge * scale, -edge * scale));
    }
    for (const auto &value : plate.value(u"bodies"_s).toArray()) {
        const auto item = value.toObject();
        QPointF corner(item.value(u"x"_s).toDouble(), item.value(u"y"_s).toDouble());
        if (moved && keyOf(item) == movedKey)
            corner = *moved;
        const QSizeF size(item.value(u"width"_s).toDouble() * scale, item.value(u"depth"_s).toDouble() * scale);
        const QRectF footprint(QPointF(area.left() + corner.x() * scale, area.bottom() - corner.y() * scale - size.height()), size);
        auto colour = colours.value(item.value(u"body"_s).toString(), palette.color(QPalette::Highlight));
        painter.setPen(QPen(colour.darker(160), 1));
        painter.setBrush(colour);
        painter.drawRect(footprint);
    }
}

void PlateCanvas::paintEvent(QPaintEvent * /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (m_dimmed)
        painter.setOpacity(0.4);
    paintPlate(painter, QRectF(rect()).adjusted(scaled(MARGIN), scaled(MARGIN), -scaled(MARGIN), -scaled(MARGIN)), m_plate, m_bed, m_colours,
               palette(), m_at, m_dragged);
}

void PlateCanvas::mousePressEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton || m_dimmed || scale() <= 0)
        return QWidget::mousePressEvent(event);
    const auto bed = bedRect();
    const QPointF at((event->position().x() - bed.left()) / scale(), (bed.bottom() - event->position().y()) / scale());
    for (const auto &value : m_plate.value(u"bodies"_s).toArray()) {
        const auto item = value.toObject();
        const QRectF footprint(item.value(u"x"_s).toDouble(), item.value(u"y"_s).toDouble(), item.value(u"width"_s).toDouble(),
                               item.value(u"depth"_s).toDouble());
        if (footprint.contains(at)) {
            m_dragged = keyOf(item);
            m_grabbed = at - footprint.topLeft();
            m_at = footprint.topLeft();
            return;
        }
    }
}

void PlateCanvas::mouseMoveEvent(QMouseEvent *event) {
    if (m_dragged.isEmpty() || scale() <= 0)
        return QWidget::mouseMoveEvent(event);
    const auto bed = bedRect();
    const QPointF at((event->position().x() - bed.left()) / scale(), (bed.bottom() - event->position().y()) / scale());
    m_at = at - m_grabbed;
    update();
}

void PlateCanvas::mouseReleaseEvent(QMouseEvent *event) {
    if (m_dragged.isEmpty())
        return QWidget::mouseReleaseEvent(event);
    const auto key = m_dragged;
    const auto at = m_at;
    m_dragged.clear();
    m_at.reset();
    update();
    if (at)
        emit moved(key.section(u'/', 0, -2), key.section(u'/', -1).toInt(), std::round(at->x() * 10) / 10, std::round(at->y() * 10) / 10);
}

PlateStrip::PlateStrip(QWidget *parent)
    : QWidget(parent), m_canvas(new PlateCanvas(this)), m_row(new QWidget(this)), m_state(new QLabel(this)), m_leftOff(new QLabel(this)),
      m_said(new QLabel(this)), m_again(new QPushButton(tr("Pack again"), this)) {
    setObjectName(u"SCR-PRINT-01.E5"_s);
    setAccessibleName(tr("Plates"));
    m_canvas->setObjectName(u"plateCanvas"_s);
    m_canvas->setAccessibleName(tr("Chosen plate"));
    m_state->setObjectName(u"plateState"_s);
    m_leftOff->setObjectName(u"plateLeftOff"_s);
    m_said->setObjectName(u"plateSaid"_s);
    m_again->setObjectName(u"packAgain"_s);
    m_again->setAccessibleName(tr("Pack again"));
    m_leftOff->setWordWrap(true);
    m_said->setWordWrap(true);
    m_said->hide();
    auto *top = new QHBoxLayout; // the thumbnails beside the state, so that a short window has room for the view
    top->addWidget(m_state, 1);
    top->addWidget(m_row);
    top->addWidget(m_again);
    auto *row = new QHBoxLayout(m_row);
    row->setContentsMargins(0, 0, 0, 0);
    row->addStretch();
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 6, 4, 6, 4);
    layout->addLayout(top);
    layout->addWidget(m_canvas, 1);
    layout->addWidget(m_leftOff);
    layout->addWidget(m_said);
    connect(m_again, &QPushButton::clicked, this, &PlateStrip::packWanted);
    connect(m_canvas, &PlateCanvas::moved, this, &PlateStrip::moved);
    whenScaled(*this, [this] { // the thumbnails are pictures of a size
        if (isVisible())
            showPlates(m_plates, m_bed, m_colours);
    });
}

void PlateStrip::showPlates(const QJsonObject &plates, QSizeF bed, const QHash<QString, QColor> &colours) {
    m_plates = plates;
    m_bed = bed;
    m_colours = colours;
    const auto list = plates.value(u"plates"_s).toArray();
    m_chosen = std::clamp(m_chosen, 0, std::max(0, static_cast<int>(list.size()) - 1));
    qDeleteAll(m_thumbnails);
    m_thumbnails.clear();
    auto *row = static_cast<QHBoxLayout *>(m_row->layout());
    for (int index = 0; index < list.size(); ++index) {
        const auto plate = list.at(index).toObject();
        const auto group = plate.value(u"colour"_s).toString().isEmpty()
                               ? plate.value(u"material"_s).toString()
                               : plate.value(u"material"_s).toString() + u' ' + plate.value(u"colour"_s).toString();
        auto *button = new QToolButton(m_row);
        button->setObjectName(u"plate%1"_s.arg(index + 1));
        button->setText(tr("Plate %1 · %2").arg(index + 1).arg(group));
        button->setAccessibleName(button->text());
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setCheckable(true);
        button->setAutoExclusive(true);
        QPixmap picture(QSize(scaled(THUMBNAIL), scaled(THUMBNAIL) * 2 / 3) * devicePixelRatioF());
        picture.setDevicePixelRatio(devicePixelRatioF());
        picture.fill(Qt::transparent);
        {
            QPainter painter(&picture);
            PlateCanvas::paintPlate(painter, QRectF(QPointF(1, 1), QSizeF(scaled(THUMBNAIL) - 2, scaled(THUMBNAIL) * 2 / 3 - 2)), plate, bed, colours,
                                    palette());
        }
        button->setIcon(QIcon(picture));
        button->setIconSize(QSize(scaled(THUMBNAIL), scaled(THUMBNAIL) * 2 / 3));
        connect(button, &QToolButton::clicked, this, [this, index] { choose(index); });
        row->insertWidget(index, button);
        m_thumbnails.append(button);
    }
    QStringList left;
    for (const auto &value : plates.value(u"leftOff"_s).toArray())
        left.append(value.toObject().value(u"name"_s).toString());
    m_leftOff->setText(left.isEmpty() ? QString() : tr("Fits on no plate: %1").arg(left.join(u", "_s)));
    m_leftOff->setVisible(!left.isEmpty());
    const bool stale = plates.value(u"outOfDate"_s).toBool();
    m_state->setText(stale ? tr("The model changed · Pack again") : list.size() == 1 ? tr("1 plate · drag a body to move it") : tr("%1 plates · drag a body to move it").arg(list.size()));
    m_again->setVisible(stale);
    setVisible(plates.value(u"packed"_s).toBool());
    showChosen();
}

void PlateStrip::say(const QString &text) {
    m_said->setText(text);
    m_said->setVisible(!text.isEmpty());
}

void PlateStrip::choose(int plate) {
    m_chosen = plate;
    showChosen();
}

void PlateStrip::showChosen() {
    const auto list = m_plates.value(u"plates"_s).toArray();
    const auto plate = m_chosen < list.size() ? list.at(m_chosen).toObject() : QJsonObject{};
    if (m_chosen < m_thumbnails.size())
        m_thumbnails.at(m_chosen)->setChecked(true);
    m_canvas->showPlate(plate, m_bed, m_colours, m_plates.value(u"outOfDate"_s).toBool());
}

QString PlateStrip::state() const { return m_state->text(); }
