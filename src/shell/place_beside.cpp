#include "place_beside.h"

#include "interface_scale.h"
#include "view_corner.h"

#include <QPoint>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QWidget>

#include <algorithm>
#include <cstdlib>
#include <optional>
#include <tuple>
#include <utility>

namespace {

int area(const QRect &covered) { return covered.isEmpty() ? 0 : covered.width() * covered.height(); }

} // namespace

QRect placeBeside(const QRect &about, const QSize &size, const QSize &room, const QList<QRect> &taken, const QList<QRect> &seen, const QRect &now) {
    const int away = scaled(18);
    const int right = about.x() + about.width() - 1, bottom = about.y() + about.height() - 1;
    QList<int> across{right + away, about.x() - away - size.width()}, down{bottom + away, about.y() - away - size.height()};
    if (about.width() > 1 || about.height() > 1) { // also along its sides, or inside it
        across << about.x() << right - size.width() << (about.x() + right - size.width()) / 2 << about.x() + away << right - away - size.width();
        down << about.y() << bottom - size.height() << (about.y() + bottom - size.height()) / 2 << about.y() + away << bottom - away - size.height();
    }
    for (const auto &other : taken) {
        across << other.x() + other.width() << other.x() - size.width();
        down << other.y() + other.height() << other.y() - size.height();
    }
    using Rank = std::tuple<int, int, int>; // what is covered, what can't be seen, then how far it is from where it would be without that
    const auto rankOf = [&](const QRect &place) {
        int covered = about.width() == 1 && about.height() == 1 && place.contains(about.topLeft()) ? area(QRect({}, room)) : 0, hidden = 0;
        for (const auto &other : taken)
            covered += area(other & place);
        for (const auto &other : seen)
            hidden += area(other & place);
        const int beside = std::max({place.x() - right, about.x() - place.x() - place.width(), 0});
        const int above = std::max({place.y() - bottom, about.y() - place.y() - place.height(), 0});
        return Rank(covered, hidden, std::abs(std::max(beside, above) - away));
    };
    std::optional<Rank> least;
    QRect best;
    for (const int y : std::as_const(down))
        for (const int x : std::as_const(across)) {
            const QRect place({std::clamp(x, 0, std::max(0, room.width() - size.width())), std::clamp(y, 0, std::max(0, room.height() - size.height()))}, size);
            const auto rank = rankOf(place);
            if (!least || rank < *least) {
                least = rank;
                best = place;
            }
        }
    if (now.size() == size && QRect({}, room).contains(now)) {
        const auto [covered, hidden, distance] = rankOf(now);
        if (std::pair(covered, hidden) <= std::pair(std::get<0>(*least), std::get<1>(*least)) && distance <= std::max(scaled(100), std::get<2>(*least)))
            return now;
    }
    return best;
}

QList<QRect> pressedOver(const QWidget &view, const QWidget &except) {
    QList<QRect> found;
    for (const auto *child : view.findChildren<QWidget *>(Qt::FindDirectChildrenOnly))
        if (child != &except && child->isVisible() && (!child->testAttribute(Qt::WA_TransparentForMouseEvents) || qobject_cast<const ViewCorner *>(child)))
            found << child->geometry();
    return found;
}

QList<QRect> lyingOver(const QWidget &view, double ratio, const QWidget *except) {
    auto found = pressedOver(view, except ? *except : view);
    for (const auto *inside = &view; inside->parentWidget() && !inside->isWindow(); inside = inside->parentWidget())
        for (const auto *other : inside->parentWidget()->findChildren<QWidget *>(Qt::FindDirectChildrenOnly))
            if (other != inside && other->isVisible() && !other->isWindow())
                if (const auto over = QRect(view.mapFromGlobal(other->mapToGlobal(QPoint())), other->size()) & view.rect(); !over.isEmpty())
                    found << over;
    for (auto &one : found)
        one = QRectF(QPointF(one.topLeft()) * ratio, QSizeF(one.size()) * ratio).toAlignedRect();
    return found;
}
