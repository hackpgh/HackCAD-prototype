#include "popups.h"

#include <QEvent>
#include <QObject>
#include <QScreen>

#include <algorithm>

namespace {

/** Hides a popup when the window that it belongs to moves or is left. */
class Hider : public QObject {
public:
    explicit Hider(QWidget &popup) : QObject(&popup), m_popup(popup) { setObjectName(QStringLiteral("popupHider")); }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() == QEvent::Move || event->type() == QEvent::Resize || event->type() == QEvent::WindowDeactivate)
            m_popup.hide();
        return QObject::eventFilter(watched, event);
    }

private:
    QWidget &m_popup;
};

} // namespace

void standOver(QWidget &popup) {
    popup.setWindowFlags(Qt::ToolTip | Qt::WindowDoesNotAcceptFocus);
    popup.setAttribute(Qt::WA_ShowWithoutActivating);
    popup.setFocusPolicy(Qt::NoFocus);
    popup.hide();
}

QRect onScreen(const QWidget &widget) { return {widget.mapToGlobal(QPoint()), widget.size()}; }

QPoint pointBelow(const QWidget &widget, const QSize &size, const QRect &place) {
    const auto room = widget.window()->screen()->availableGeometry();
    int y = place.bottom() + 3;
    if (y + size.height() > room.bottom() && place.top() - 2 - size.height() >= room.top())
        y = place.top() - 2 - size.height();
    y = std::clamp(y, room.top(), std::max(room.top(), room.bottom() - size.height()));
    return {std::clamp(place.left(), room.left(), std::max(room.left(), room.right() - size.width())), y};
}

void showBelow(QWidget &popup, const QRect &place) {
    auto *window = popup.parentWidget()->window();
    popup.move(pointBelow(*window, popup.size(), place));
    popup.show();
    popup.raise();
    auto *hider = popup.findChild<QObject *>(QStringLiteral("popupHider"), Qt::FindDirectChildrenOnly);
    if (!hider)
        hider = new Hider(popup);
    window->removeEventFilter(hider);
    window->installEventFilter(hider);
}
