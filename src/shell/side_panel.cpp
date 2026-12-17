#include "side_panel.h"

#include "interface_scale.h"
#include "native_window.h"

#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

namespace {

constexpr int RAIL = 38, EDGE = 5, NARROWEST = 180, CENTRE = 400;
constexpr const char *NAMES[] = {"left", "right"};
constexpr int WIDTHS[] = {250, 270}; // all at 100 %, as the widths that are kept

/** The edge of a panel, which moves with the mouse. */
class Edge : public QWidget {
public:
    Edge(QWidget *parent, std::function<void(int)> moved, std::function<void()> done)
        : QWidget(parent), m_moved(std::move(moved)), m_done(std::move(done)) {
        setCursor(Qt::SplitHCursor);
    }

protected:
    void mousePressEvent(QMouseEvent *event) override { m_held = event->position().toPoint().x(); }
    void mouseMoveEvent(QMouseEvent *event) override {
        if (event->buttons() & Qt::LeftButton)
            m_moved(mapToParent(event->position().toPoint()).x() - m_held);
    }
    void mouseReleaseEvent(QMouseEvent *) override { m_done(); }

private:
    std::function<void(int)> m_moved;
    std::function<void()> m_done;
    int m_held = 0; ///< Where the mouse took hold of the edge.
};

/** Draws the icon of a part on the rail: a tree, books on a shelf, or lines with knobs. */
QIcon railIcon(const QString &name, const QColor &colour) {
    const int side = 2 * scaled(20);
    QPixmap picture(side, side);
    picture.setDevicePixelRatio(2);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(side / 40.0, side / 40.0);
    painter.setPen(QPen(colour, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (name == QLatin1String("tree")) {
        painter.drawRect(QRectF(3, 3, 5, 4));
        painter.drawPolyline(QPolygonF({{5.5, 7}, {5.5, 16}, {10, 16}}));
        painter.drawLine(QPointF(5.5, 10.5), QPointF(10, 10.5));
        painter.drawRect(QRectF(10, 8.5, 6, 4));
        painter.drawRect(QRectF(10, 14, 6, 4));
    } else if (name == QLatin1String("library")) {
        painter.drawRect(QRectF(3, 3, 3.5, 13));
        painter.drawRect(QRectF(6.5, 5, 3.5, 11));
        painter.drawPolygon(QPolygonF({{11.5, 5.5}, {14.5, 4.5}, {17.5, 15}, {14.5, 16}}));
        painter.drawLine(QPointF(2, 17.5), QPointF(18, 17.5));
    } else {
        for (const auto &[y, knob] : {std::pair{5.0, 12.0}, {10.0, 7.0}, {15.0, 13.0}}) {
            painter.drawLine(QPointF(3, y), QPointF(17, y));
            painter.setBrush(colour);
            painter.drawEllipse(QPointF(knob, y), 1.8, 1.8);
            painter.setBrush(Qt::NoBrush);
        }
    }
    return QIcon(picture);
}

/** Shows an icon in the colour of the text, also after the theme changed. */
class RailButton : public QToolButton {
public:
    RailButton(QString icon, const QString &name) : m_icon(std::move(icon)) {
        setAutoRaise(true);
        setCheckable(true);
        setToolTip(name);
        setAccessibleName(name);
        whenScaled(*this, [this] {
            setFixedSize(scaled(QSize(30, 30)));
            setIconSize(scaled(QSize(20, 20)));
            setIcon(railIcon(m_icon, palette().color(QPalette::ButtonText)));
        });
    }

protected:
    void changeEvent(QEvent *event) override {
        QToolButton::changeEvent(event);
        if (event->type() == QEvent::PaletteChange)
            setIcon(railIcon(m_icon, palette().color(QPalette::ButtonText)));
    }

private:
    QString m_icon;
};

} // namespace

PanelArea::PanelArea(Settings &settings, QWidget *parent) : QWidget(parent), m_settings(settings), m_centre(new QWidget(this)) {
    for (const auto side : {Left, Right}) {
        auto &part = m_sides[side];
        const auto name = QString::fromLatin1(NAMES[side]);
        part.width = settings.panelSize(name, WIDTHS[side]);
        part.panel = new QWidget(this);
        part.panel->setObjectName(name + QStringLiteral("Panel"));
        part.panel->setAutoFillBackground(true);
        part.inside = new QVBoxLayout(part.panel);
        setScaledMargins(*part.inside, 4);
        setScaledSpacing(*part.inside, 4);
        if (hasNativeWindows()) { // the viewport has a window of its own, so what covers it needs one as well
            part.panel->setAttribute(Qt::WA_DontCreateNativeAncestors);
            part.panel->setAttribute(Qt::WA_NativeWindow);
        }
        part.rail = new QWidget(this);
        part.rail->setObjectName(name + QStringLiteral("Rail"));
        part.icons = new QVBoxLayout(part.rail);
        setScaledMargins(*part.icons, 4);
        setScaledSpacing(*part.icons, 4);
        part.icons->addStretch();
        part.edge = new Edge(this, [this, side](int x) { drag(side, x); },
                             [this, side, name] { m_settings.setPanelSize(name, m_sides[side].width); });
        part.edge->setObjectName(name + QStringLiteral("Edge"));
    }
    whenScaled(*this, [this] { arrange(); });
}

void PanelArea::addPart(Side side, const QString &name, const QString &icon, QWidget *part, int stretch) {
    auto &to = m_sides[side];
    auto *heading = new QLabel(name);
    to.inside->addWidget(heading);
    to.inside->addWidget(part, stretch);
    auto *button = new RailButton(icon, name);
    button->setObjectName(icon + QStringLiteral("Icon"));
    connect(button, &QToolButton::clicked, this, [this, side] { openPanel(side, !m_sides[side].open); });
    to.icons->insertWidget(to.icons->count() - 1, button);
}

void PanelArea::setNarrow(bool narrow) {
    if (narrow == m_narrow)
        return;
    m_narrow = narrow;
    for (auto &side : m_sides)
        side.open = false;
    arrange();
    emit panelsChanged();
    emit narrowChanged(narrow);
}

void PanelArea::openPanel(Side side, bool open) {
    if (!m_narrow || m_sides[side].open == open)
        return arrange(); // which also sets the icon right that was clicked
    const bool focused = m_sides[side].panel->isAncestorOf(focusWidget()) || m_sides[side].rail->isAncestorOf(focusWidget());
    m_sides[side].open = open;
    arrange();
    if (open)
        focusSide(side);
    else if (focused)
        m_centre->setFocus(); // not into what is hidden
    emit panelsChanged();
}

void PanelArea::closePanels() {
    for (const auto side : {Left, Right})
        if (m_sides[side].open)
            openPanel(side, false);
}

void PanelArea::focusSide(Side side) {
    const auto &part = m_sides[side];
    auto *from = m_narrow && !part.open ? part.rail : part.panel;
    for (auto *widget : from->findChildren<QWidget *>())
        if (widget->isVisibleTo(this) && widget->isEnabled() && (widget->focusPolicy() & Qt::TabFocus)) {
            widget->setFocus(Qt::TabFocusReason);
            return;
        }
    from->setFocus(Qt::TabFocusReason);
}

void PanelArea::resizeEvent(QResizeEvent *) { arrange(); }

/** Makes a panel so wide that its edge is at x, as long as the viewport keeps its least width. */
void PanelArea::drag(Side side, int x) {
    const int wanted = side == Left ? x : width() - x - scaled(EDGE);
    const int other = scaled(m_sides[side == Left ? Right : Left].width);
    const int most = std::max(scaled(NARROWEST), width() - other - 2 * scaled(EDGE) - scaled(CENTRE));
    m_sides[side].width = int(std::lround(std::clamp(wanted, scaled(NARROWEST), most) / interfaceScale()));
    arrange();
}

/** Gives every part its place. */
void PanelArea::arrange() {
    const int high = height();
    int from = 0, to = width();
    for (const auto side : {Left, Right}) {
        auto &part = m_sides[side];
        const bool left = side == Left;
        const int wide = std::clamp(scaled(part.width), scaled(NARROWEST), std::max(scaled(NARROWEST), width() - scaled(RAIL) - 2 * scaled(EDGE)));
        part.rail->setVisible(m_narrow);
        part.edge->setVisible(!m_narrow);
        part.panel->setVisible(!m_narrow || part.open);
        for (auto *button : part.rail->findChildren<QToolButton *>())
            button->setChecked(part.open);
        if (m_narrow) {
            part.rail->setGeometry(left ? 0 : width() - scaled(RAIL), 0, scaled(RAIL), high);
            part.panel->setGeometry(left ? scaled(RAIL) : width() - scaled(RAIL) - wide, 0, wide, high);
            (left ? from : to) += left ? scaled(RAIL) : -scaled(RAIL);
        } else {
            // Panels that were wide in a larger window share what the viewport leaves them.
            const int most = std::max(scaled(NARROWEST), (width() - scaled(CENTRE)) / 2 - scaled(EDGE));
            const int shown = std::min(wide, std::max(most, width() - scaled(CENTRE) - 2 * scaled(EDGE) - scaled(m_sides[left ? Right : Left].width)));
            part.panel->setGeometry(left ? 0 : width() - shown, 0, shown, high);
            part.edge->setGeometry(left ? shown : width() - shown - scaled(EDGE), 0, scaled(EDGE), high);
            (left ? from : to) += left ? shown + scaled(EDGE) : -shown - scaled(EDGE);
        }
    }
    m_centre->setGeometry(from, 0, std::max(0, to - from), high);
    for (const auto &part : m_sides)
        if (m_narrow && part.open)
            part.panel->raise();
}
