#include "render_support.h"

#include "cut.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace render {
namespace {

void put(float (&to)[4], const Vec3 &v, double w = 0) {
    to[0] = static_cast<float>(v.x);
    to[1] = static_cast<float>(v.y);
    to[2] = static_cast<float>(v.z);
    to[3] = static_cast<float>(w);
}

/** The near and the far depth that take in all of some boxes. */
std::pair<double, double> depths(const Camera &camera, const std::vector<Bounds> &boxes) {
    double closest = std::numeric_limits<double>::infinity(), farthest = -closest;
    for (const Bounds &box : boxes) {
        for (int corner = 0; corner < 8; ++corner) {
            const Vec3 p{corner & 1 ? box.high.x : box.low.x, corner & 2 ? box.high.y : box.low.y,
                         corner & 4 ? box.high.z : box.low.z};
            const double depth = camera.project(p, {}).depth;
            closest = std::min(closest, depth);
            farthest = std::max(farthest, depth);
        }
    }
    if (!(closest <= farthest))
        return {1, 2};
    const double room = std::max({(farthest - closest) * 0.01, camera.height * 0.01, 1e-3});
    closest -= room;
    farthest += room;
    if (camera.perspective) {
        farthest = std::max(farthest, camera.height * 1e-3);
        closest = std::max(closest, farthest * 1e-5); // in front of the eye
    }
    return {closest, farthest};
}

} // namespace

float fade_of(const View &view, const std::string &id, const Body &body) {
    if (view.display == Display::xray || (view.display == Display::wireframe && body.segments.empty()))
        return XRAY_ALPHA;
    return view.display != Display::wireframe && view.in_front.contains(id) ? IN_FRONT_ALPHA : 1;
}

std::optional<View> dressed(const Scene &scene, const View &view) {
    if (view.display != Display::xray && view.display != Display::wireframe && view.in_front.empty())
        return std::nullopt;
    std::optional<View> result;
    for (const auto &[id, body] : scene.bodies()) {
        const float fade = fade_of(view, id, *body);
        if (fade == 1)
            continue;
        if (!result)
            result = view;
        result->colours.try_emplace(id, view.style.face).first->second.alpha *= fade;
    }
    return result;
}

ViewData view_data(const Scene &scene, const View &view) {
    std::vector<Bounds> boxes;
    for (const auto &[id, body] : scene.bodies())
        boxes.push_back(box_of(body));
    if (view.origin_planes)
        boxes.push_back({{-view.plane_half, -view.plane_half, -view.plane_half}, {view.plane_half, view.plane_half, view.plane_half}});
    for (const Layer &layer : view.layers)
        boxes.push_back(layer.body->bounds);
    const auto [closest, farthest] = depths(view.camera, boxes);
    const Camera &camera = view.camera;
    ViewData data{};
    data.matrix = camera.matrix(view.size, closest, farthest);
    put(data.size, {view.size.width, view.size.height, 0});
    put(data.right, camera.right());
    put(data.up, camera.up());
    put(data.back, camera.back());
    put(data.eye, camera.perspective ? camera.eye() : Vec3{}, camera.perspective ? 1 : 0);
    put(data.pixel, {(camera.perspective ? 2 * HALF_VIEW : camera.height) / view.size.height, 0, 0});
    constexpr double DASH = 10; // the least length of a dash with its gap, in units of the desktop; it doubles rather than crawl while zooming
    data.pixel[1] = static_cast<float>(std::exp2(std::ceil(std::log2(DASH * view.scale * camera.height / view.size.height))));
    const Slice *const slice = scene.slice();
    if (slice)
        put(data.cut, slice->cut.normal, slice->cut.distance);
    else
        put(data.cut, {}, 1); // in front of which nothing is
    return data;
}

std::vector<PaintData> paint_table(const Scene &scene, const View &view) {
    std::vector<PaintData> paint(LOOKS + BODY_PAINTS * view.colours.size() + view.face_colours.size());
    enum class Under : std::uint8_t { nothing, the_cut, hatching, dashes }; // what the shaders do with it: shape.w
    const auto mix = [&](std::size_t which, const Colour &c, double line_width, double towards_eye, bool lit, Under under = Under::the_cut) {
        paint[which] = {{c.red, c.green, c.blue, c.alpha},
                        {static_cast<float>(line_width * view.scale), static_cast<float>(towards_eye * view.scale), lit ? 1.0F : 0.0F,
                         static_cast<float>(under)}};
    };
    constexpr double HATCH_APART = 8, HATCH_WIDTH = 1.3; // across its lines, in pixels at 100 %
    const auto hatched = [&](std::size_t which, const Colour &c) { mix(which, c, HATCH_APART, HATCH_WIDTH, true, Under::hatching); };
    const Style &style = view.style;
    mix(FACE, style.face, 0, 0, true);
    mix(HOVER_FACE, style.hover_face, 0, 0, true);
    mix(SELECTED_FACE, style.selected_face, 0, 0, true);
    const auto edges = [&](std::size_t plain, std::size_t hovered, std::size_t selected, float alpha, Under under = Under::the_cut) {
        const auto seen = [alpha](Colour c) {
            c.alpha *= alpha;
            return c;
        };
        mix(plain, seen(style.edge), 1.3, 1, false, under);
        mix(hovered, style.hover_edge, 2, 1.5, false);
        mix(selected, style.selected_edge, 3.5, 1.5, false);
    };
    edges(EDGE, HOVER_EDGE, SELECTED_EDGE, 1);
    mix(HOVER_DOT, style.hover_edge, 7, 3, false);
    mix(SELECTED_DOT, style.selected_edge, 9, 3, false);
    mix(PLANE, style.plane, 0, 0, false, Under::nothing);
    mix(PLANE_EDGE, style.plane_edge, 1.3, 0, false, Under::nothing);
    hatched(CAP, style.face);
    for (std::size_t i = 0; i < std::min(view.layers.size(), LAYERS); ++i) {
        const Layer &layer = view.layers[i];
        mix(PAINTS + 2 * i, layer.fill, 0, 0, false, Under::nothing);
        mix(PAINTS + 2 * i + 1, layer.line, layer.width, 1.5, false, Under::nothing); // over a face that they lie in
    }
    std::size_t own = LOOKS;
    for (const auto &[body, colour] : view.colours) {
        const auto as_clear = [alpha = colour.alpha](Colour c) {
            c.alpha = alpha;
            return c;
        };
        mix(own + OWN_FACE, colour, 0, 0, true);
        mix(own + OWN_HOVER_FACE, as_clear(style.hover_face), 0, 0, true);
        mix(own + OWN_SELECTED_FACE, as_clear(style.selected_face), 0, 0, true);
        const Body *const drawn = scene.find(body);
        const float fade = drawn ? fade_of(view, body, *drawn) : 1; // of its faces only
        edges(own + OWN_EDGE, own + OWN_HOVER_EDGE, own + OWN_SELECTED_EDGE, std::min(colour.alpha / fade, 1.0F),
              fade == IN_FRONT_ALPHA ? Under::dashes : Under::the_cut);
        hatched(own + OWN_CAP, colour);
        own += BODY_PAINTS;
    }
    for (const FaceColour &face : view.face_colours) {
        Colour shown = face.colour;
        if (const auto body = view.colours.find(face.body); body != view.colours.end())
            shown.alpha = body->second.alpha;
        mix(own++, shown, 0, 0, true);
    }
    return paint;
}

std::vector<StandData> stand_table(const Scene &scene) {
    std::vector<StandData> stands;
    const auto add = [&stands](const Placement &at) {
        const auto &t = at.turn;
        const std::array rows{t[0], t[1], t[2], at.shift.x, t[3], t[4], t[5], at.shift.y, t[6], t[7], t[8], at.shift.z};
        std::ranges::transform(rows, stands.emplace_back().rows, [](double number) { return static_cast<float>(number); });
    };
    add({});
    for (const auto &[id, body] : scene.bodies())
        if (!body.at.stays())
            add(body.at);
    return stands;
}

std::vector<Marked> marked_items(const Scene &scene, const View &view) {
    std::vector<Marked> marked;
    for (const Item &item : view.selected)
        marked.push_back({&item, true});
    if (view.hovered && std::find(view.selected.begin(), view.selected.end(), *view.hovered) == view.selected.end())
        marked.push_back({&*view.hovered, false});
    std::erase_if(marked, [&](const Marked &m) { return !scene.has(*m.item); });
    std::stable_sort(marked.begin(), marked.end(), [](const Marked &a, const Marked &b) { return a.selected < b.selected; });
    return marked;
}

Dots corner_dots(const Scene &scene, const std::vector<Marked> &marked) {
    Dots dots;
    for (const auto &[item, selected] : marked) {
        if (item->kind != Kind::vertex)
            continue;
        const Placed &body = scene.bodies().at(item->body);
        const Vec3 p = body.at.point(body->corners[item->number - 1]);
        const float x = static_cast<float>(p.x), y = static_cast<float>(p.y), z = static_cast<float>(p.z);
        dots.corners.push_back({{x, y, z}, {x, y, z}, 0});
        ++(selected ? dots.selected : dots.hovered);
    }
    return dots;
}

std::vector<FlatData> flat_shapes(const View &view) {
    std::vector<FlatData> flat;
    const auto add_flat = [&](const Rectangle &r, const Colour &c) {
        flat.push_back({{static_cast<float>(r.from.x), static_cast<float>(r.from.y), static_cast<float>(r.to.x), static_cast<float>(r.to.y)},
                        {c.red * c.alpha, c.green * c.alpha, c.blue * c.alpha, c.alpha}});
    };
    for (const Area &area : view.areas)
        add_flat(area.place, area.colour);
    for (const Label &label : view.labels) {
        const Vec2 from{std::round(label.at.x), std::round(label.at.y)}; // on whole pixels, or letters would blur
        add_flat({from, from + Vec2{static_cast<double>(label.image->width), static_cast<double>(label.image->height)}}, {1, 1, 1, 1});
    }
    return flat;
}

double origin_plane_half(const std::optional<Bounds> &bodies) {
    if (!bodies)
        return ORIGIN_PLANES.high.x;
    const Vec3 size = bodies->high - bodies->low;
    const double farthest = std::max({std::abs(bodies->low.x), std::abs(bodies->low.y), std::abs(bodies->low.z), std::abs(bodies->high.x),
                                      std::abs(bodies->high.y), std::abs(bodies->high.z)});
    return std::max(ORIGIN_PLANES.high.x, farthest + 0.1 * std::max({size.x, size.y, size.z}));
}

std::shared_ptr<const Body> origin_planes(double half) {
    static std::mutex guard; // pictures may be drawn on other threads
    static std::shared_ptr<const Body> last; // the planes seldom change size, and the renderer keeps what it uploaded by its address
    static double last_half = 0;
    const std::lock_guard<std::mutex> lock(guard);
    if (last && last_half == half)
        return last;
    last_half = half;
    last = [R = static_cast<float>(half)] {
        std::vector<float> positions, normals, lines;
        std::vector<std::uint32_t> triangles, faces, starts{0}, edges;
        const auto add = [](std::vector<float> &to, const float (&p)[3]) { to.insert(to.end(), p, p + 3); };
        for (int axis = 0; axis < 3; ++axis) {
            float corners[4][3]{};
            const float sides[4][2] = {{-R, -R}, {R, -R}, {R, R}, {-R, R}};
            float normal[3]{};
            normal[axis] = 1;
            for (int i = 0; i < 4; ++i) {
                corners[i][(axis + 1) % 3] = sides[i][0];
                corners[i][(axis + 2) % 3] = sides[i][1];
            }
            const auto first = static_cast<std::uint32_t>(positions.size() / 3);
            for (int i = 0; i < 5; ++i) {
                if (i < 4) {
                    add(positions, corners[i]);
                    add(normals, normal);
                }
                add(lines, corners[i % 4]);
            }
            for (const std::uint32_t i : {0, 1, 2, 0, 2, 3})
                triangles.push_back(first + i);
            faces.insert(faces.end(), 2, static_cast<std::uint32_t>(axis + 1));
            starts.push_back(static_cast<std::uint32_t>(lines.size() / 3));
            edges.push_back(static_cast<std::uint32_t>(axis + 1));
        }
        return std::make_shared<const Body>(hc_mesh{positions.size() / 3, positions.data(), normals.data(), faces.size(),
                                                    triangles.data(), faces.data(), edges.size(), starts.data(), edges.data(),
                                                    lines.data()});
    }();
    return last;
}

} // namespace render
