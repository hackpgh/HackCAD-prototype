#include "assembly_scene.h"

#include "detail.h"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

void widen(std::optional<render::Bounds> &all, const render::Bounds &more) {
    if (!all) {
        all = more;
        return;
    }
    all->low = {std::min(all->low.x, more.low.x), std::min(all->low.y, more.low.y), std::min(all->low.z, more.low.z)};
    all->high = {std::max(all->high.x, more.high.x), std::max(all->high.y, more.high.y), std::max(all->high.z, more.high.z)};
}

/** The way to the instances above a path and to itself, the outermost first. */
QStringList wayTo(const QString &path) {
    QStringList way;
    for (qsizetype slash = path.indexOf(u'/'); slash >= 0; slash = path.indexOf(u'/', slash + 1))
        way << path.left(slash);
    return way << path;
}

/** The first of these that a path is or is in; empty for none. */
QString holderOf(const QString &path, const QSet<QString> &holders) {
    if (!holders.isEmpty())
        for (const auto &one : wayTo(path))
            if (holders.contains(one))
                return one;
    return {};
}

/** Where the part at a path stands in the project, with what is moved for now. */
render::Placement placeOf(const AssemblyList &list, const AssemblyList::Place &place, const QHash<QString, render::Placement> &moved) {
    const auto way = moved.isEmpty() ? QStringList() : place.path.split(u'/');
    if (std::ranges::none_of(way, [&](const QString &id) { return moved.contains(id); }))
        return place.at;
    render::Placement all;
    for (const auto &id : way)
        if (const auto *one = list.instance(id))
            all = all.then_inside(moved.value(id, one->at));
    return all;
}

} // namespace

std::string assembly_scene::idOf(const QString &path, const QString &body) { return (path + u':' + body).toStdString(); }

QString assembly_scene::pathOf(const std::string &id) { return QString::fromStdString(id.substr(0, id.find(':'))); }

std::string assembly_scene::bodyOf(const std::string &id) { return id.substr(id.find(':') + 1); }

render::Scene assembly_scene::build(const AssemblyList &list, const render::Scene &bodies, const Look &look) {
    struct Drawn {
        std::string id;
        render::Placed placed;
        QString group; ///< The simplified one that it is in.
    };
    std::vector<Drawn> drawn;
    QHash<QString, std::optional<render::Bounds>> boxes;
    for (const auto &place : list.places) {
        const auto *source = place.missing || place.hidden ? nullptr : list.source(place.source);
        if (!source)
            continue;
        auto at = placeOf(list, place, look.moved);
        if (!holderOf(place.path, look.dragged).isEmpty())
            at.shift = at.shift + look.by;
        const auto group = holderOf(place.path, look.simplified);
        for (const auto &body : source->bodies) {
            const auto found = bodies.bodies().find(body.toStdString());
            if (found == bodies.bodies().end())
                continue; // it is not built yet, or has no shape
            render::Placed placed{.body = found->second.body, .at = at};
            if (!group.isEmpty())
                widen(boxes[group], render::box_of(placed));
            drawn.push_back({idOf(place.path, body), std::move(placed), group});
        }
    }
    render::Scene scene;
    for (auto &one : drawn) {
        if (!one.group.isEmpty() && look.ready.contains(one.placed.body)) {
            const auto size = boxes[one.group]->high - boxes[one.group]->low;
            const double allowed = std::min({size.x, size.y, size.z}) * SIZE_SHARE / 2; // it may be off on both sides
            const auto &levels = one.placed.body->levels();
            for (auto level = levels.rbegin(); level != levels.rend(); ++level)
                if (level->error <= allowed) {
                    one.placed.body = level->body;
                    break;
                }
        }
        scene.set(one.id, std::move(one.placed));
    }
    return scene;
}

std::optional<render::Bounds> assembly_scene::boundsOf(const render::Scene &scene, const QStringList &paths) {
    const QSet<QString> wanted(paths.begin(), paths.end());
    std::optional<render::Bounds> all;
    for (const auto &[id, placed] : scene.bodies())
        if (paths.isEmpty() || !holderOf(pathOf(id), wanted).isEmpty())
            widen(all, render::box_of(placed));
    return all;
}
