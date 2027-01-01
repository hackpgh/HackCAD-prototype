#include "timeline_step.h"

#include "interface_scale.h"
#include "sketch_links.h"
#include "theme.h"
#include "warning_sign.h"

#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionToolButton>

#include <optional>

namespace {

/** Between the picture and the border of the button, and between it and the name. */
constexpr int PAD = 4;

} // namespace

TimelineStep::TimelineStep(const QString &name, const QString &description) : StepButton(name, description) {
    m_wheel.setInterval(90);
    connect(&m_wheel, &QTimer::timeout, this, [this] {
        m_turn = (m_turn + 30) % 360;
        update(pictureRect());
    });
}

void TimelineStep::setFree(bool free) {
    m_free = free;
    setProperty("free", free); // for the tests
    update();
}

void TimelineStep::setLinked(bool linked) {
    if (m_linked == linked)
        return;
    m_linked = linked;
    update();
}

void TimelineStep::setEdited(bool edited) {
    if (m_edited == edited)
        return;
    m_edited = edited;
    setProperty("edited", edited); // for the tests
    update();
}

void TimelineStep::setInstance(bool instance, bool broken) {
    m_instance = instance;
    m_broken = broken;
    setProperty("instance", instance); // for the tests
    setProperty("broken", broken);
    updateGeometry();
    update();
}

QRect TimelineStep::chainRect() const {
    const auto side = scaled(12);
    return m_instance ? QRect(width() - side - scaled(3), height() - side - scaled(2), side, side) : QRect();
}

void TimelineStep::mouseReleaseEvent(QMouseEvent *event) {
    m_chainClicked = chainRect().contains(event->position().toPoint());
    StepButton::mouseReleaseEvent(event);
}

void TimelineStep::setShowsPicture(bool shows) {
    if (m_showsPicture == shows)
        return;
    m_showsPicture = shows;
    if (!shows)
        setPicture({}, false);
    updateGeometry();
    update();
}

void TimelineStep::setPicture(const QPixmap &picture, bool pending) {
    m_picture = picture;
    m_pending = pending && m_showsPicture;
    setProperty("pending", m_pending); // for the tests
    setProperty("hasPicture", !picture.isNull());
    if (m_pending && !m_wheel.isActive())
        m_wheel.start();
    else if (!m_pending)
        m_wheel.stop();
    update();
}

QRect TimelineStep::pictureRect() const {
    const QSize size(scaled(PICTURE.width()), scaled(PICTURE.height()));
    return {QPoint((width() - size.width()) / 2, scaled(PAD)), size};
}

QSize TimelineStep::sizeHint() const {
    if (!m_showsPicture)
        return StepButton::sizeHint() + QSize(m_instance ? 2 * scaled(14) : 0, 0); // room for the chain, on both sides as the name is centred
    const QFontMetrics metrics(font());
    return {scaled(PICTURE.width() + 2 * PAD), scaled(PICTURE.height() + 3 * PAD) + metrics.height()};
}

void TimelineStep::paintEvent(QPaintEvent *event) {
    if (!m_showsPicture) {
        StepButton::paintEvent(event);
    } else {
        QPainter painter(this);
        QStyleOptionToolButton option;
        initStyleOption(&option);
        option.text.clear();
        option.icon = {};
        style()->drawComplexControl(QStyle::CC_ToolButton, &option, &painter, this); // the panel of a hovered or chosen step
        paintPicture(painter);
        // The name under the picture, with the mark before it.
        auto line = rect().adjusted(scaled(PAD), pictureRect().bottom() + scaled(PAD), -scaled(PAD), -scaled(PAD) / 2);
        if (const auto &marked = mark()) {
            const auto size = scaled(14);
            markIcon(marked->kind).paint(&painter, QRect(line.left(), line.center().y() - size / 2, size, size));
            line.setLeft(line.left() + size + scaled(3));
        }
        painter.setFont(font());
        painter.setPen(palette().color(isChecked() ? QPalette::Text : QPalette::ButtonText));
        painter.drawText(line, Qt::AlignHCenter | Qt::AlignVCenter, QFontMetrics(font()).elidedText(text(), Qt::ElideRight, line.width()));
        paintMarkFrame(painter);
    }
    if (m_free || m_linked || m_edited || m_instance) {
        QPainter painter(this);
        paintSigns(painter);
    }
}

void TimelineStep::paintPicture(QPainter &painter) {
    const auto at = pictureRect();
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    const auto kind = mark() ? std::optional(mark()->kind) : std::nullopt;
    if (kind == StepMark::Kind::NotBuilt || m_picture.isNull()) { // a field of the same size, so that the steps stay in line
        auto grey = palette().color(QPalette::PlaceholderText);
        painter.setPen(QPen(grey, scaled(1.0), kind == StepMark::Kind::NotBuilt ? Qt::DashLine : Qt::SolidLine));
        grey.setAlphaF(0.08);
        painter.setBrush(grey);
        painter.drawRoundedRect(QRectF(at).adjusted(0.5, 0.5, -0.5, -0.5), scaled(2.0), scaled(2.0));
    } else {
        painter.drawPixmap(at, m_picture);
        if (kind == StepMark::Kind::Suppressed || kind == StepMark::Kind::Off) { // switched off: the shape before it, faded
            auto ground = palette().color(QPalette::Window);
            ground.setAlphaF(0.5);
            painter.fillRect(at, ground);
        }
    }
    if (kind == StepMark::Kind::Failed) { // a cross over the last shape that was built, and a warning triangle (S3)
        const auto red = wrongColour(palette());
        painter.setPen(QPen(red, scaled(2.0)));
        const auto inner = QRectF(at).adjusted(scaled(8.0), scaled(8.0), -scaled(8.0), -scaled(8.0));
        painter.drawLine(inner.topLeft(), inner.bottomRight());
        painter.drawLine(inner.topRight(), inner.bottomLeft());
        drawWarningSign(painter, {at.left() + scaled(4.0), at.bottom() - scaled(4.0)}, palette());
    }
    if (m_pending) { // a small wheel in the upper right corner (S7)
        const double size = scaled(12.0);
        const QRectF wheel(at.right() - size - scaled(4.0), at.top() + scaled(4.0), size, size);
        painter.setPen(QPen(palette().color(QPalette::Highlight), scaled(2.0), Qt::SolidLine, Qt::RoundCap));
        painter.setBrush(Qt::NoBrush);
        painter.drawArc(wheel, -m_turn * 16, 270 * 16);
    }
    painter.restore();
}

void TimelineStep::paintSigns(QPainter &painter) {
    painter.setRenderHint(QPainter::Antialiasing);
    if (m_edited) { // an amber frame of 2 px, as the banner over the view has
        const double width = scaled(2.0);
        painter.setPen(QPen(checkColour(palette()), width));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(width / 2, width / 2, -width / 2, -width / 2), scaled(3.0), scaled(3.0));
    }
    if (m_free) { // a dot of 6 px in the upper right corner, in the blue of free sketch lines
        const double size = scaled(6.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(viewColours(palette()).sketchFree);
        painter.drawEllipse(QRectF(width() - size - scaled(2.0), scaled(2.0), size, size));
    }
    if (m_instance)
        drawChain(painter, QRectF(chainRect()).adjusted(0, scaled(2.0), 0, -scaled(2.0)), m_broken ? wrongColour(palette()) : palette().color(QPalette::Highlight));
    if (m_linked) { // two links of a chain, 7 × 4 px, in the upper left corner
        painter.setPen(QPen(palette().color(QPalette::Highlight), scaled(1.2)));
        painter.setBrush(Qt::NoBrush);
        const double w = scaled(5.0), h = scaled(4.0), at = scaled(2.0);
        painter.drawRoundedRect(QRectF(at, at, w, h), h / 2, h / 2);
        painter.drawRoundedRect(QRectF(at + w * 0.6, at + h * 0.5, w, h), h / 2, h / 2);
    }
}
