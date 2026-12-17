#include "view_corner.h"

#include "interface_scale.h"
#include "screen_part.h"

#include <QImage>

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <optional>
#include <utility>

namespace {

constexpr int GAP = 2; // between the widget and the row

} // namespace

ViewCorner::ViewCorner(QWidget &view, const QList<QAction *> &faces)
    : QWidget(&view), m_cube(new ViewCube(this)), m_axes(new AxisWidget(this)), m_row(new ViewRow(view, this)) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E8"), tr("View cube"));
    nameScreenPart(*m_cube, QLatin1StringView("SCR-SHELL-06.E1"), tr("View cube"));
    nameScreenPart(*m_axes, QLatin1StringView("SCR-SHELL-06.E7"), tr("Axis widget"));
    setAttribute(Qt::WA_TransparentForMouseEvents); // the view passes the pointer on
    m_cube->addActions(faces);                      // for screen readers
    // Room for the larger one, so that the row stays under the pointer when a click swaps them; both stand right on the row.
    whenScaled(*this, [this] {
        const auto room = m_cube->sizeHint().expandedTo(m_axes->sizeHint());
        setFixedSize(std::max(room.width(), m_row->width()), room.height() + scaled(GAP) + m_row->height());
        for (QWidget *widget : std::initializer_list<QWidget *>{m_cube, m_axes})
            widget->move((width() - widget->width()) / 2, room.height() - widget->height());
        m_row->move((width() - m_row->width()) / 2, height() - m_row->height());
        m_picture.reset();
    });
    connect(m_axes, &AxisWidget::changed, this, &ViewCorner::forgetPicture);
    connect(m_row, &ViewRow::changed, this, &ViewCorner::forgetPicture);
    connect(&m_row->swap(), &QAbstractButton::clicked, this, [this] {
        show(m_shown == CornerWidget::Cube ? CornerWidget::Axes : CornerWidget::Cube);
        emit switched(m_shown);
    });
    show(CornerWidget::Cube);
}

void ViewCorner::show(CornerWidget widget) {
    if (widget == m_shown)
        return;
    m_shown = widget;
    const bool cube = widget == CornerWidget::Cube;
    m_cube->setVisible(cube);
    m_axes->setVisible(!cube);
    setAccessibleName(cube ? m_cube->accessibleName() : m_axes->accessibleName());
    m_row->offerWidget(cube ? CornerWidget::Axes : CornerWidget::Cube);
    hover(std::nullopt);
    forgetPicture();
}

void ViewCorner::setCamera(const render::Camera &camera) {
    m_cube->setCamera(camera);
    m_axes->setCamera(camera);
    m_picture.reset();
}

void ViewCorner::hover(const std::optional<QPointF> &at) {
    const auto on = [&](const QWidget &widget, CornerWidget which) {
        return at && which == m_shown ? std::optional(widget.mapFromParent(*at)) : std::nullopt;
    };
    const bool cube = m_cube->hover(on(*m_cube, CornerWidget::Cube)), axes = m_axes->hover(on(*m_axes, CornerWidget::Axes));
    m_rowHovered = at && QRectF(m_row->geometry()).contains(*at);
    m_row->hover(at ? std::optional(m_row->mapFromParent(*at)) : std::nullopt);
    if (cube || axes)
        forgetPicture();
}

bool ViewCorner::isHovered() const { return m_rowHovered || m_cube->isHovered() || m_axes->isHovered(); }

bool ViewCorner::contains(const QPointF &at) const {
    if (QRectF(m_row->geometry()).contains(at))
        return true;
    return m_shown == CornerWidget::Cube ? directionAt(at).has_value() : m_axes->contains(m_axes->mapFromParent(at));
}

std::optional<render::Direction> ViewCorner::directionAt(const QPointF &at) const {
    return m_shown == CornerWidget::Cube ? m_cube->directionAt(m_cube->mapFromParent(at)) : std::nullopt;
}

void ViewCorner::forgetPicture() {
    m_picture.reset();
    emit changed();
}

std::shared_ptr<const render::Image> ViewCorner::picture() {
    if (m_picture)
        return m_picture;
    const double scale = devicePixelRatio();
    QImage picture(size() * scale, QImage::Format_RGBA8888_Premultiplied);
    picture.setDevicePixelRatio(scale);
    picture.fill(Qt::transparent);
    render(&picture, QPoint(), QRegion(), QWidget::DrawChildren);
    auto image = std::make_shared<render::Image>();
    image->width = std::uint32_t(picture.width());
    image->height = std::uint32_t(picture.height());
    for (int y = 0; y < picture.height(); ++y)
        image->pixels.insert(image->pixels.end(), picture.constScanLine(y), picture.constScanLine(y) + picture.width() * 4);
    return m_picture = std::move(image);
}
