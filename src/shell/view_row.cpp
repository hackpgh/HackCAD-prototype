#include "view_row.h"

#include "axis_widget.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "renderer.h"
#include "theme.h"
#include "view_pictures.h"

#include <QApplication>
#include <QFocusEvent>
#include <QImage>
#include <QPainter>
#include <QScreen>
#include <QToolTip>

#include <algorithm>
#include <optional>
#include <utility>

namespace {

constexpr int SIDE = 24, PICTURE = 16; // of a button, and of the picture in it, at 100 %
constexpr int BETWEEN = 2;             // two buttons
constexpr int AWAY = 6;                // a tooltip from the row
constexpr double GRID_HALO = 0.7;     // of the floor grid, whose lines are 2 to 4 px apart: the 1.3 px of the others would fill the gaps

/** Takes away the tooltip of a button, if it is the one that shows. */
void hideToolTip(const QWidget &button) {
    if (!button.toolTip().isEmpty() && QToolTip::isVisible() && QToolTip::text() == button.toolTip())
        QToolTip::hideText();
}

} // namespace

ViewButton::ViewButton(QLatin1StringView clause, QWidget *parent) : QAbstractButton(parent) {
    setObjectName(clause);
    setFocusPolicy(Qt::TabFocus); // a click leaves the keys with the viewport
    setCursor(Qt::ArrowCursor);   // not that of the view
    setScaledFixedSize(*this, {SIDE, SIDE});
    connect(this, &QAbstractButton::pressed, this, &ViewButton::refresh);
    connect(this, &QAbstractButton::released, this, &ViewButton::refresh);
    connect(this, &QAbstractButton::toggled, this, &ViewButton::refresh);
}

void ViewButton::setLook(Draw draw, const QString &name, const QString &tip, double halo) {
    if (tip != toolTip())
        hideToolTip(*this);
    m_halo = halo;
    m_draw = std::move(draw);
    setAccessibleName(name);
    setToolTip(tip);
    refresh();
}

void ViewButton::setHovered(bool hovered) {
    if (std::exchange(m_hovered, hovered) != hovered)
        refresh();
}

void ViewButton::refresh() {
    update();
    emit changed();
}

void ViewButton::focusInEvent(QFocusEvent *event) {
    QAbstractButton::focusInEvent(event);
    refresh();
    if (event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason || event->reason() == Qt::ShortcutFocusReason)
        emit reached();
}

void ViewButton::focusOutEvent(QFocusEvent *event) {
    QAbstractButton::focusOutEvent(event);
    refresh();
}

/** The picture alone, as large as the button. */
QImage ViewButton::picture(const QPalette &palette) const {
    QImage image(size() * devicePixelRatio(), QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(devicePixelRatio());
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    const double side = scaled(double(PICTURE));
    painter.translate((width() - side) / 2, (height() - side) / 2);
    painter.scale(side / PICTURE_SIDE, side / PICTURE_SIDE);
    m_draw(painter, palette);
    return image;
}

void ViewButton::paintEvent(QPaintEvent *) {
    if (!m_draw)
        return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto colours = viewColours(palette());
    auto used = palette();
    if (m_hovered || isDown() || isChecked() || hasFocus()) {
        auto ground = used.color(QPalette::Button);
        QPen frame(colours.cubeEdge, scaled(1.0));
        if (isChecked()) {
            ground = used.color(QPalette::Highlight).darker(125);
            used.setColor(QPalette::ButtonText, used.color(QPalette::HighlightedText));
            frame.setColor(colours.edge);
        }
        if (hasFocus())
            frame = QPen(colours.accent, scaled(2.0));
        const auto inside = [this](double by) { return QRectF(rect()).adjusted(by, by, -by, -by); };
        painter.setPen(frame);
        painter.setBrush(isDown() ? ground.darker(115) : ground);
        painter.drawRoundedRect(inside(frame.widthF() / 2), scaled(3.0), scaled(3.0));
        if (hasFocus() && isChecked()) { // the blue of the focus is near that of the ground
            painter.setPen(QPen(used.color(QPalette::ButtonText), scaled(1.0)));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(inside(scaled(2.5)), scaled(1.5), scaled(1.5));
        }
        painter.drawImage(0, 0, picture(used));
        return;
    }
    const auto lines = picture(used);
    auto halo = lines;
    QPainter tint(&halo);
    tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
    tint.fillRect(rect(), colours.background);
    tint.end();
    const double away = scaled(m_halo), slant = away * 0.7;
    for (const auto &by : {QPointF(away, 0), QPointF(-away, 0), QPointF(0, away), QPointF(0, -away), QPointF(slant, slant), QPointF(-slant, slant),
                           QPointF(slant, -slant), QPointF(-slant, -slant)})
        painter.drawImage(by, halo);
    painter.drawImage(0, 0, lines);
}

ViewRow::ViewRow(QWidget &view, QWidget *parent)
    : QWidget(parent), m_view(view), m_swap(add(QLatin1StringView("SCR-SHELL-06.E8"))), m_pan(add(QLatin1StringView("SCR-SHELL-06.E9"))),
      m_orbit(add(QLatin1StringView("SCR-SHELL-06.E10"))), m_projection(add(QLatin1StringView("SCR-SHELL-06.E2"))),
      m_display(add(QLatin1StringView("SCR-SHELL-06.E3"))) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-06.E11"), tr("View buttons"));
#ifdef Q_OS_MACOS
    const auto orbitTip = tr("Orbit: drag to turn the view, also over the model; clicks select nothing (Option + scroll)");
    const auto panTip = tr("Pan: drag to move the view (Option + drag, Control + scroll)");
#else
    const auto orbitTip = tr("Orbit: drag to turn the view, also over the model; clicks select nothing (Alt + scroll)");
    const auto panTip = tr("Pan: drag to move the view (Alt + drag, Ctrl + scroll)");
#endif
    m_pan->setLook(&drawHand, tr("Pan"), panTip);
    m_orbit->setLook([](QPainter &painter, const QPalette &palette) { drawTurning(painter, palette); }, tr("Orbit"), orbitTip);
    offerWidget(CornerWidget::Axes);
    describeProjection();
    showDisplay(render::Display::shaded_edges);
    whenScaled(*this, [this] { place(); });
}

/** Makes a button at the end of the row. */
ViewButton *ViewRow::add(QLatin1StringView clause) {
    auto *button = new ViewButton(clause, this);
    m_buttons << button;
    connect(button, &ViewButton::changed, this, &ViewRow::changed);
    connect(button, &QAbstractButton::clicked, this, [button] { hideToolTip(*button); });
    connect(button, &ViewButton::reached, this, [this, button] { // later, as Qt takes a tooltip away when the focus moves
        if (button->hasFocus())
            showToolTip(*button);
    }, Qt::QueuedConnection);
    return button;
}

void ViewRow::place() {
    int right = 0;
    for (auto *button : std::as_const(m_buttons)) {
        button->move(right, 0);
        right += button->width() + scaled(BETWEEN);
    }
    setFixedSize(right - scaled(BETWEEN), scaled(SIDE));
}

void ViewRow::offerWidget(CornerWidget widget) {
    hideToolTips();
    if (widget == CornerWidget::Axes)
        m_swap->setLook(&AxisWidget::drawPicture, tr("Show axes"), tr("Show axes: drag them to turn the model freely"));
    else
        m_swap->setLook(&drawCube, tr("Show view cube"), tr("Show view cube: click a side to look at it"));
}

void ViewRow::showProjection(bool perspective) {
    if (std::exchange(m_perspective, perspective) != perspective)
        describeProjection();
}

void ViewRow::setProjectionKey(bool works) {
    if (std::exchange(m_projectionKey, works) != works)
        describeProjection();
}

void ViewRow::describeProjection() {
    const auto key = m_projectionKey ? QStringLiteral(" (O)") : QString();
    if (m_perspective)
        m_projection->setLook(&drawFloorGrid, tr("Perspective"), tr("Perspective: far things look smaller.\nClick for a flat view%1").arg(key), GRID_HALO);
    else
        m_projection->setLook(&drawFlatGrid, tr("Orthographic"), tr("Flat view (orthographic): parallel edges stay parallel.\nClick for perspective%1").arg(key), GRID_HALO);
}

QString ViewRow::nameOf(render::Display display) {
    switch (display) {
    case render::Display::shaded: return tr("Shaded");
    case render::Display::wireframe: return tr("Wireframe");
    case render::Display::xray: return tr("X-ray");
    case render::Display::shaded_edges: break;
    }
    return tr("Shaded with edges");
}

void ViewRow::showDisplay(render::Display display) {
    const auto says = [display] {
        switch (display) {
        case render::Display::shaded: return tr("Shaded: only the faces.");
        case render::Display::wireframe: return tr("Wireframe: only the edges, also those behind. Click again at the same place to reach what is behind.");
        case render::Display::xray: return tr("X-ray: see through everything. Click again at the same place to reach what is behind.");
        case render::Display::shaded_edges: break;
        }
        return tr("Shaded with edges: the faces and the edges you can see.");
    }();
    m_display->setLook([display](QPainter &painter, const QPalette &palette) { drawDisplay(painter, palette, display); }, nameOf(display),
                       tr("%1\nClick to choose how the model is drawn").arg(says));
}

ViewButton *ViewRow::buttonAt(const QPointF &at) const {
    for (auto *button : m_buttons)
        if (QRectF(button->geometry()).contains(at))
            return button;
    return nullptr;
}

void ViewRow::hover(const std::optional<QPointF> &at) {
    const auto *on = at ? buttonAt(*at) : nullptr;
    for (auto *button : std::as_const(m_buttons))
        button->setHovered(button == on);
}

bool ViewRow::press(const QPointF &at) {
    if (!QRectF(rect()).contains(at))
        return false;
    m_pressed = buttonAt(at);
    drag(at);
    return true;
}

void ViewRow::drag(const QPointF &at) {
    if (!m_pressed)
        return;
    m_pressed->setDown(buttonAt(at) == m_pressed);
    emit changed();
}

void ViewRow::release(const QPointF &at) {
    auto *pressed = m_pressed;
    cancel();
    if (pressed && buttonAt(at) == pressed)
        pressed->click();
}

void ViewRow::cancel() {
    if (auto *pressed = std::exchange(m_pressed, nullptr)) {
        pressed->setDown(false);
        emit changed();
    }
}

bool ViewRow::showToolTipAt(const QPointF &at) {
    const auto *button = buttonAt(at);
    if (button)
        showToolTip(*button);
    return button;
}

/** Shows a tooltip close under the row, or above it at the bottom of the screen, and never over it. */
void ViewRow::showToolTip(const ViewButton &button) {
    if (!button.isVisible())
        return;
    // The places come from the view: the window that the corner has over a view with a window of its own is not seen.
    const auto toScreen = [this](const QPoint &at) { return m_view.mapToGlobal(mapTo(&m_view, at)); };
    const auto start = toScreen({button.x(), button.height()});
    QToolTip::showText(start, button.toolTip(), &m_view, QRect(button.mapTo(&m_view, QPoint()), button.size()));
    // Qt leaves room for the pointer, up to 40 pixels, which says nothing to whoever came with a key and may end on the row.
    for (auto *tip : QApplication::topLevelWidgets()) {
        if (!tip->inherits("QTipLabel") || !tip->isVisible())
            continue;
        int y = start.y() + scaled(AWAY);
        const int high = tip->frameGeometry().height();
        if (y + high > m_view.screen()->geometry().bottom())
            y = toScreen({}).y() - scaled(AWAY) - high;
        const auto screen = m_view.screen()->geometry();
        const int x = std::max(screen.left(), std::min(tip->x(), screen.right() + 1 - tip->frameGeometry().width())); // the longer ones too
        tip->move(x, y);
    }
}

/** Takes away the tooltip of any of the buttons. */
void ViewRow::hideToolTips() {
    for (const auto *button : std::as_const(m_buttons))
        hideToolTip(*button);
}

void ViewRow::hideEvent(QHideEvent *event) {
    cancel();
    hideToolTips();
    QWidget::hideEvent(event);
}
