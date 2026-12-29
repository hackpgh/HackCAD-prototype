#include "core/drawing/sizes.h"

#include "core/drawing/holes.h"
#include "core/attach/attachment.h"
#include "core/drawing/lines.h"
#include "core/eval/model_steps.h"
#include "core/eval/steps.h"
#include "core/features/hole.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/measure.h"
#include "core/marks/face_marks.h"
#include "core/sketch/commands.h"
#include "core/sketch/dimensions.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::drawing {
namespace {

using Form = Measured::Form;
using kernel::Vec3;

constexpr double PI = std::numbers::pi;
/** Lengths and radii that differ by less are the same (mm), and directions whose product differs by less from 0 or 1. */
constexpr double SAME = 1e-4, STRAIGHT = 1e-6;

constexpr const char *NOT_DRAWN = "A drawing cannot show this size yet";
constexpr const char *IN_TABLE = "The hole table says where holes stand";
constexpr const char *SLOTS = "The callout of a slotted hole is not built yet";
constexpr const char *NOT_SEEN = "No edge of it is left on the part";

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 plus(const Vec3 &a, const Vec3 &b, double times = 1) { return {a.x + b.x * times, a.y + b.y * times, a.z + b.z * times}; }
double length(const Vec3 &a) { return std::sqrt(dot(a, a)); }

/** A word of a file for people: `horizontal_distance` as `horizontal distance`, `headDepth` as `head depth`. */
std::string plain_words(const std::string &word) {
    std::string words;
    for (const char c : word) {
        if (std::isupper(static_cast<unsigned char>(c)))
            words += ' ';
        words += c == '_' ? ' ' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return words;
}

/** The circles and arcs of a radius that a step made on a body, one for each axis. */
std::vector<InSpace> round_edges(const attach::Body &body, const std::string &id, const std::string &step, double radius) {
    const auto anatomy = kernel::anatomy(body.shape());
    if (!anatomy)
        return {};
    std::vector<std::uint32_t> all;
    for (std::size_t i = 0; i < anatomy->edges.size(); ++i)
        if (!anatomy->edges[i].tip)
            all.push_back(static_cast<std::uint32_t>(i + 1));
    const auto looks = kernel::looks(body.shape(), kernel::Part::edge, all);
    if (!looks)
        return {};
    std::vector<InSpace> found;
    for (std::size_t i = 0; i < all.size(); ++i) {
        if ((*looks)[i].form != kernel::Form::circle || !(*looks)[i].direction)
            continue;
        const auto size = kernel::size_of(body.shape(), kernel::Part::edge, all[i]);
        if (!size || !size->radius || !size->centre || std::abs(*size->radius - radius) > SAME)
            continue;
        const auto normal = *(*looks)[i].direction;
        if (std::any_of(found.begin(), found.end(), [&](const InSpace &one) {
                const auto apart = plus(*size->centre, one.centre, -1);
                return std::abs(dot(normal, one.normal)) > 1 - STRAIGHT &&
                       length(plus(apart, one.normal, -dot(apart, one.normal))) < SAME;
            }))
            continue;
        const auto name = body.name_of(kernel::Part::edge, all[i], id);
        if (!name || !tells_of(name->path, step))
            continue;
        InSpace one{.centre = *size->centre, .normal = normal, .radius = radius, .sweep = 2 * PI};
        const auto &ends = anatomy->edges[all[i] - 1];
        const auto places = kernel::looks(body.shape(), kernel::Part::corner, {ends.from, ends.to});
        if (!places)
            continue;
        const auto a = plus((*places)[0].centre, one.centre, -1), b = plus((*places)[1].centre, one.centre, -1);
        one.from = a;
        if (ends.from != ends.to) {
            one.sweep = std::clamp(size->length / radius, 0.0, 2 * PI);
            // Which of its two ends it starts from: the one from which it reaches the other going round the normal.
            const auto y = kernel::Vec3{normal.y * a.z - normal.z * a.y, normal.z * a.x - normal.x * a.z, normal.x * a.y - normal.y * a.x};
            const auto end = plus(plus({}, a, std::cos(one.sweep)), y, std::sin(one.sweep));
            if (length(plus(end, b, -1)) > SAME * 10)
                one.from = b;
        }
        found.push_back(one);
    }
    return found;
}

/** Round edges as one size with their count (C4), or that size without a shape when none is left. */
ModelSize round_size(ModelSize size, const std::vector<InSpace> &edges) {
    if (edges.empty()) {
        size.reason = NOT_SEEN;
        return size;
    }
    size.plain.count = static_cast<int>(edges.size());
    size.shape = edges.front();
    return size;
}

/** The entities that a chain of `equal` rules makes as large as one: itself and those. */
std::set<std::string> equals_of(const sketch::Sketch &sketch, const std::string &entity) {
    std::set<std::string> group{entity};
    for (bool grown = true; grown;) {
        grown = false;
        for (const auto &rule : sketch.constraints)
            if (rule.type == "equal" &&
                std::any_of(rule.refs.begin(), rule.refs.end(), [&](const auto &ref) { return group.contains(ref.entity); }))
                for (const auto &ref : rule.refs)
                    grown = group.insert(ref.entity).second || grown;
    }
    return group;
}

/** What a rule of a sketch measures, in space. */
ModelSize rule_size(const Feature &feature, const sketch::Sketch &sketch, const sketch::Constraint &rule, const kernel::Plane &plane) {
    ModelSize size{.source = {feature.id, rule.id}, .name = feature.name + " · " + plain_words(rule.type), .plain = {}, .shape = {}};
    size.plain.value = std::abs(*rule.value);
    size.plain.tolerance = tolerance::of(feature, rule.id, size.plain.value);
    const auto measure = sketch::measure_of(sketch, rule);
    if (!measure || measure->form == sketch::Measure::Form::arc) {
        size.reason = NOT_DRAWN;
        return size;
    }
    const auto lift = [&](const sketch::Vec &at) { return features::on_frame(plane, at.x, at.y); };
    InSpace shape{.centre = lift(measure->middle), .normal = plane.normal, .radius = measure->radius};
    const auto ray = [&](double angle, double reach) {
        return lift({measure->middle.x + std::cos(angle) * reach, measure->middle.y + std::sin(angle) * reach});
    };
    switch (measure->form) {
    case sketch::Measure::Form::straight:
        shape.first = {lift(measure->from)};
        shape.second = {lift(measure->to)};
        shape.way = plus(lift(measure->way), lift({0, 0}), -1);
        size.plain.round = rule.type == "turning_diameter";
        break;
    case sketch::Measure::Form::angle: {
        size.plain.form = Form::angle;
        const auto side = [&](std::size_t i, double angle) {
            const auto reach = i < measure->sides.size() ? measure->sides[i] : std::pair{0.0, 1.0};
            const double far_end = std::max({reach.first, reach.second, 1.0});
            return std::vector<Vec3>{ray(angle, std::clamp(std::min(reach.first, reach.second), 0.0, far_end)), ray(angle, far_end)};
        };
        shape.first = side(0, measure->start);
        shape.second = side(1, measure->start + measure->sweep);
        break;
    }
    default:
        size.plain.form = measure->form == sketch::Measure::Form::diameter ? Form::diameter : Form::radius;
        shape.sweep = std::min(std::abs(measure->sweep), 2 * PI);
        shape.from = plus(ray(measure->sweep < 0 ? measure->start + measure->sweep : measure->start, 1), shape.centre, -1);
        if (!rule.refs.empty())
            size.plain.count = static_cast<int>(equals_of(sketch, rule.refs.front().entity).size());
        break;
    }
    size.shape = std::move(shape);
    return size;
}

/** The value of a setting that a step works with; 0 when it has none. */
double value(const eval::Step &step, const std::string &name) {
    const auto found = step.values.find(name);
    return found == step.values.end() ? 0 : found->second;
}

std::string choice(const eval::Step &step, const std::string &name) {
    const auto found = step.references.find(name);
    return found == step.references.end() ? std::string() : found->second;
}

/** The corners of what an extrusion pushes out, in space, and the way it goes. */
struct Pushed {
    std::vector<Vec3> corners;
    Vec3 way;
};

Pushed pushed(const Model &model, const eval::Step &step, const Feature &feature) {
    Pushed result{.corners = {}, .way = {0, 0, 1}};
    if (!step.references.contains("regions")) { // a block, with a corner in the origin
        const double width = value(step, "width"), depth = value(step, "depth");
        result.corners = {{0, 0, 0}, {width, 0, 0}, {width, depth, 0}, {0, depth, 0}};
        return result;
    }
    const auto sketch_id = feature.params.find("sketch");
    const auto *id = sketch_id == feature.params.end() ? nullptr : sketch_id->second.as<std::string>();
    const auto sketch = id ? attach::feature_of(model, *id) : nullptr;
    if (!sketch)
        return result;
    const auto plane = attach::place_of(model, *sketch).face.plane;
    result.way = plus({}, plane.normal, (choice(step, "reverse") == "yes" ? -1 : 1) / length(plane.normal));
    const auto add = [&](const kernel::Point2 &at) { result.corners.push_back(features::on_frame(plane, at.x, at.y)); };
    for (const auto &region : eval::model_steps::regions_from(choice(step, "regions"), plane))
        for (const auto &piece : region.profile.outer) {
            if (const auto *line = std::get_if<kernel::Line>(&piece)) {
                add(line->from);
                add(line->to);
            } else if (const auto *arc = std::get_if<kernel::Arc>(&piece)) {
                add(arc->from);
                add(arc->through);
                add(arc->to);
            } else if (const auto *free = std::get_if<kernel::Bezier>(&piece)) {
                for (const double along : {0.0, 0.25, 0.5, 0.75, 1.0})
                    add(kernel::point_on(*free, along));
            } else if (const auto *circle = std::get_if<kernel::Circle>(&piece)) {
                for (const double turn : {0.0, 0.5, 1.0, 1.5})
                    add({circle->centre.x + circle->radius * std::cos(turn * PI), circle->centre.y + circle->radius * std::sin(turn * PI)});
            }
        }
    return result;
}

/** A length between two levels along the way of an extrusion. */
InSpace between(const Pushed &pushed, double from, double to) {
    InSpace shape{.way = pushed.way};
    for (const auto &corner : pushed.corners) {
        shape.first.push_back(plus(corner, pushed.way, from));
        shape.second.push_back(plus(corner, pushed.way, to));
    }
    return shape;
}

/** What a setting of an extrusion measures; nothing when it is none of those that a drawing can show. */
std::optional<InSpace> extruded(const Model &model, const eval::Step &step, const Feature &feature, const std::string &setting) {
    const auto shape = pushed(model, step, feature);
    if (shape.corners.empty())
        return std::nullopt;
    if (!step.references.contains("regions") && setting != "distance") {
        const bool width = setting == "width";
        const auto &c = shape.corners;
        return InSpace{.first = width ? std::vector<Vec3>{c[0], c[3]} : std::vector<Vec3>{c[0], c[1]},
                       .second = width ? std::vector<Vec3>{c[1], c[2]} : std::vector<Vec3>{c[3], c[2]},
                       .way = width ? Vec3{1, 0, 0} : Vec3{0, 1, 0}};
    }
    const double offset = value(step, "offset"), distance = value(step, "distance");
    const auto direction = choice(step, "direction");
    if (setting == "offset")
        return between(shape, 0, offset);
    if (setting == "distance2")
        return between(shape, offset - value(step, "distance2"), offset);
    if (setting == "distance" && direction == "symmetric")
        return between(shape, offset - distance / 2, offset + distance / 2);
    if (setting == "distance")
        return between(shape, offset, offset + distance);
    return std::nullopt;
}

/** The callout of a hole, and where its positions are typed (C4). */
void add_hole(std::vector<ModelSize> &sizes, const attach::Body *body, const std::string &id, const eval::Step &step, const Feature &feature) {
    ModelSize callout{.source = {feature.id, "hole"}, .name = feature.name, .plain = callout_of(step), .shape = {}};
    take_tolerances(callout.plain, feature);
    if (choice(step, "kind") == "slot") {
        callout.reason = SLOTS;
        sizes.push_back(std::move(callout));
    } else {
        sizes.push_back(round_size(std::move(callout), body ? round_edges(*body, id, feature.id, value(step, "diameter") / 2)
                                                            : std::vector<InSpace>{}));
    }
    const auto positions = feature.params.find("positions");
    const auto *list = positions == feature.params.end() ? nullptr : positions->second.as<json::Array>();
    for (std::size_t i = 0; list && i < list->size(); ++i)
        if ((*list)[i].member("x"))
            sizes.push_back({.source = {feature.id, "position-" + std::to_string(i + 1)},
                             .name = feature.name + " · position " + std::to_string(i + 1),
                             .plain = {},
                             .shape = {},
                             .reason = IN_TABLE});
}

void add_step(std::vector<ModelSize> &sizes, const Model &model, const attach::Bodies &bodies, const std::string &id, const eval::Step &step,
              const Feature &feature) {
    if (feature.type == "hole") {
        add_hole(sizes, bodies(id).get(), id, step, feature);
        return;
    }
    const auto type = eval::registry().find(feature.type);
    if (type == eval::registry().end())
        return;
    const bool extrude = feature.type == "extrude";
    const auto extent = feature.params.find("extent");
    const bool ends_elsewhere = extrude && (!choice(step, "toFace").empty() ||
                                            (extent != feature.params.end() && extent->second.as<std::string>() && *extent->second.as<std::string>() == "layers"));
    std::set<double> radii;
    for (const auto &[setting, amount] : step.values) {
        const bool listed = std::find(type->second.sizes.begin(), type->second.sizes.end(), setting) != type->second.sizes.end();
        const bool group = (feature.type == "fillet" || feature.type == "chamfer") && setting.starts_with("size");
        const bool taper = setting == "taper";
        if ((!listed && !group && !taper) || amount == 0 || (setting == "distance" && ends_elsewhere) ||
            (setting == "distance2" && choice(step, "direction") != "two_distances"))
            continue;
        ModelSize size{.source = {feature.id, setting}, .name = feature.name + " · " + (group ? "size" : plain_words(setting)), .plain = {}, .shape = {}};
        size.plain.value = std::abs(amount);
        size.plain.tolerance = tolerance::of(feature, setting, size.plain.value);
        if (taper) {
            size.plain.form = Form::angle;
            size.plain.value = std::abs(amount) * PI / 180;
        }
        if (group && feature.type == "fillet") {
            size.plain.form = Form::radius;
            if (!radii.insert(amount).second)
                continue; // the edges of an equal group are counted with the first
            const auto body = bodies(id);
            sizes.push_back(round_size(std::move(size), body ? round_edges(*body, id, feature.id, amount) : std::vector<InSpace>{}));
            continue;
        }
        if (extrude && !taper)
            size.shape = extruded(model, step, feature, setting);
        if (!size.shape)
            size.reason = NOT_DRAWN;
        sizes.push_back(std::move(size));
    }
}

/** A face marked as machined, as sizes meet it. */
struct Machined {
    kernel::Form form;
    Vec3 at, direction;
    double radius = 0;
};

std::vector<Machined> machined_faces(const Model &model, const eval::Plan &plan, const attach::Bodies &bodies) {
    std::vector<Machined> faces;
    for (const auto &one : marks::marks_now(model, plan, bodies)) {
        const auto body = one.stands() && one.mark.machined() ? bodies(one.body) : nullptr;
        const auto looks = body ? kernel::looks(body->shape(), kernel::Part::face, one.numbers) : kernel::Result<std::vector<kernel::Looks>>(std::vector<kernel::Looks>{});
        for (std::size_t i = 0; looks && i < looks->size(); ++i) {
            const auto &face = (*looks)[i];
            const auto round = face.form == kernel::Form::cylinder ? kernel::size_of(body->shape(), kernel::Part::face, one.numbers[i]) : kernel::Result<kernel::Size>(kernel::Size{});
            if (face.direction && round)
                faces.push_back({.form = face.form, .at = round->centre.value_or(face.centre), .direction = *face.direction, .radius = round->radius.value_or(0)});
        }
    }
    return faces;
}

/** Whether a size is measured to a face: one of its ends lies in a flat one, or it is the size of a round one. */
bool measures(const InSpace &shape, const Machined &face) {
    const auto away = [&](const Vec3 &point) { return plus(point, face.at, -1); };
    if (shape.radius > 0)
        return face.form == kernel::Form::cylinder && std::abs(face.radius - shape.radius) < SAME &&
               std::abs(dot(shape.normal, face.direction)) > 1 - STRAIGHT &&
               length(plus(away(shape.centre), face.direction, -dot(away(shape.centre), face.direction))) < SAME;
    const auto lies = [&](const std::vector<Vec3> &points) {
        return !points.empty() && std::all_of(points.begin(), points.end(), [&](const Vec3 &point) { return std::abs(dot(away(point), face.direction)) < SAME; });
    };
    return face.form == kernel::Form::flat && std::abs(dot(shape.way, face.direction)) > 1 - STRAIGHT && (lies(shape.first) || lies(shape.second));
}

} // namespace

bool tells_of(const std::string &path, const std::string &step) {
    for (auto at = path.find(step + "/"); at != std::string::npos; at = path.find(step + "/", at + 1))
        if (at == 0 || !(std::isalnum(static_cast<unsigned char>(path[at - 1])) || path[at - 1] == '-'))
            return true;
    return false;
}

std::vector<ModelSize> sizes_of(const Model &model, const eval::Plan &plan, const attach::Bodies &bodies, const Part &part,
                                const std::string &only, Sketches sketches) {
    std::vector<ModelSize> sizes;
    /** The steps that are built, each with its body. */
    std::map<std::string, std::pair<const eval::Step *, std::string>> built;
    for (const auto &body : plan.bodies)
        if (body.part == part.id)
            for (const auto &step : body.steps)
                if (!step.suppressed)
                    built.try_emplace(step.id, &step, body.merged_into.empty() ? body.id : body.merged_into);
    // A sketch counts while a step that is built uses it.
    const auto used = [&](const std::string &sketch) {
        return std::any_of(part.features.begin(), part.features.end(), [&](const auto &user) {
            return user->type != "sketch" && built.contains(user->id) &&
                   json::write(json::Value{user->params}).find('"' + sketch + '"') != std::string::npos;
        });
    };
    for (const auto &feature : part.features) {
        if (!only.empty() && feature->id != only)
            continue;
        if (feature->type == "sketch") {
            if (feature->suppressed || (sketches == Sketches::used && !used(feature->id)))
                continue;
            const auto read = sketch_commands::read(model, feature->id);
            const auto *sketch = std::get_if<sketch::Sketch>(&read);
            if (!sketch)
                continue;
            const auto plane = attach::place_of(model, *feature).face.plane;
            for (const auto &rule : sketch->constraints)
                if (rule.value && rule.driving)
                    sizes.push_back(rule_size(*feature, *sketch, rule, plane));
        } else if (const auto step = built.find(feature->id); step != built.end()) {
            add_step(sizes, model, bodies, step->second.second, *step->second.first, *feature);
        }
    }
    if (model.face_marks) {
        const auto faces = machined_faces(model, plan, bodies);
        for (auto &size : sizes)
            size.machined = size.shape && std::any_of(faces.begin(), faces.end(), [&](const Machined &face) { return measures(*size.shape, face); });
    }
    return sizes;
}

std::optional<Measured> seen_in(const ModelSize &size, const kernel::Look &look) {
    if (!size.shape)
        return std::nullopt;
    const auto &shape = *size.shape;
    auto result = size.plain;
    const auto seen = [&](const std::vector<Vec3> &points) {
        std::vector<kernel::Point2> flat;
        for (const auto &point : points)
            flat.push_back(seen_at(look, point));
        return flat;
    };
    result.first = seen(shape.first);
    result.second = seen(shape.second);
    if (result.form == Form::straight) {
        if (std::abs(dot(shape.way, look.direction)) > STRAIGHT)
            return std::nullopt;
        result.way = seen_at(look, shape.way);
        // Along its line it is level or points up, so that a label keeps its side.
        if (result.way.x < -STRAIGHT || (std::abs(result.way.x) <= STRAIGHT && result.way.y < 0))
            result.way = {-result.way.x, -result.way.y};
        return result;
    }
    const double facing = -dot(shape.normal, look.direction);
    if (std::abs(facing) < 1 - STRAIGHT)
        return std::nullopt;
    result.centre = seen_at(look, shape.centre);
    if (result.form == Form::angle)
        return result;
    result.radius = shape.radius;
    result.sweep = shape.sweep;
    const auto from = seen_at(look, shape.from);
    result.start = std::atan2(from.y, from.x) - (facing > 0 ? 0 : shape.sweep); // from behind it runs the other way
    return result;
}

} // namespace core::drawing
