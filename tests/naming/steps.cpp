#include "steps.h"

#include "core/features/extrude.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>

namespace steps {
namespace {

using eval::Inputs;
using eval::Solid;
using kernel::From;
using kernel::Point2;
using kernel::Result;
using What = kernel::From::What;

struct Drawn {
    kernel::Outline curves;
    std::vector<std::string> ids;
};

/** Reads drawn(): `line-1 0 0;arc-1 10 0 11 1;...`, where a piece ends where the next begins. */
Drawn read(const std::string &text) {
    std::vector<Corner> corners;
    std::istringstream pieces(text);
    for (std::string piece; std::getline(pieces, piece, ';');) {
        std::istringstream words(piece);
        Corner corner{"", 0, 0};
        words >> corner.id >> corner.x >> corner.y;
        for (double number = 0; words >> number;)
            corner.bulge.push_back(number);
        corners.push_back(std::move(corner));
    }
    Drawn result;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto &from = corners[i], &to = corners[(i + 1) % corners.size()];
        const Point2 a{from.x, from.y}, b{to.x, to.y};
        if (from.bulge.size() == 1)
            result.curves.emplace_back(kernel::Circle{a, from.bulge[0]});
        else if (from.bulge.size() == 2)
            result.curves.emplace_back(kernel::Arc{a, {from.bulge[0], from.bulge[1]}, b});
        else
            result.curves.emplace_back(kernel::Line{a, b});
        result.ids.push_back(from.id);
    }
    return result;
}

/** Puts a tool into or out of the body, or makes it the body. */
Result<Solid> apply(const Inputs &in, const std::string &how, const kernel::Shape &tool, const naming::FaceNames &names) {
    if (how == "new")
        return Solid{tool, names};
    if (!in.body)
        return kernel::Failure{kernel::Error::bad_input, "There is no body before it."};
    double tolerance = 0;
    const auto made = kernel::combine_traced(how == "join" ? kernel::Boolean::join : kernel::Boolean::cut, in.body->shape, tool, &tolerance);
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&in.body->faces, &names}), tolerance};
}

Result<Solid> outline_step(const Inputs &in) {
    const auto &step = in.step;
    kernel::Profile profile;
    profile.plane.origin.z = step.values.at("z");
    std::vector<std::vector<std::string>> ids;
    for (const auto &[name, text] : step.references)
        if (name.starts_with("outline")) {
            auto drawn = read(text);
            (ids.empty() ? profile.outer : profile.holes.emplace_back()) = std::move(drawn.curves);
            ids.push_back(std::move(drawn.ids));
        }
    const auto made = features::evaluate({profile}, {step.values.at("height")});
    if (!made)
        return made.failure();
    return apply(in, step.references.at("how"), made->shape, features::names(*made, step.id, step.references.at("region"), ids));
}

Result<Solid> hole_step(const Inputs &in) {
    const auto &v = in.step.values;
    kernel::Profile profile{{kernel::Circle{{v.at("x"), v.at("y")}, v.at("radius")}}, {}, {}};
    profile.plane.origin.z = v.at("top");
    const auto tool = kernel::extrude_traced(profile, {0, 0, -1}, v.at("depth"));
    if (!tool)
        return tool.failure();
    const auto names = naming::follow(tool->faces, {}, [&](const From &from) {
        return in.step.id + "/point-1/" + (from.what == What::piece ? "bore" : from.what == What::end ? "bottom" : "top");
    });
    return apply(in, "cut", tool->shape, names);
}

/** A fillet or a chamfer of the picked edges. Its faces are called after the names that were picked, not after today's. */
Result<Solid> edge_step(const Inputs &in, bool is_round) {
    std::vector<std::uint32_t> edges;
    for (const auto &pick : in.picks)
        edges.insert(edges.end(), pick.numbers.begin(), pick.numbers.end());
    const double size = in.step.values.at("size");
    const auto made = is_round ? kernel::round_edges(in.body->shape, edges, size) : kernel::bevel_edges(in.body->shape, edges, size);
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&in.body->faces}, [&](const From &from) {
        if (from.what == What::corner)
            return naming::made_from(in.step.id, in.names->path(kernel::Part::corner, from.number), "corner");
        auto name = in.names->path(kernel::Part::edge, from.number); // of one that continues a picked edge
        for (std::size_t i = 0; i < in.picks.size(); ++i)
            if (std::count(in.picks[i].numbers.begin(), in.picks[i].numbers.end(), from.number) > 0)
                name = in.step.picks[i].path;
        return name.empty() ? std::string() : naming::made_from(in.step.id, name, is_round ? "round" : "bevel");
    })};
}

Result<Solid> pattern_step(const Inputs &in) {
    const auto &v = in.step.values;
    Solid all = *in.body;
    for (int x = 1; x <= static_cast<int>(v.at("nx")); ++x)
        for (int y = 1; y <= static_cast<int>(v.at("ny")); ++y) {
            if (x == 1 && y == 1)
                continue;
            const auto copy = kernel::moved(in.body->shape, {(x - 1) * v.at("dx"), (y - 1) * v.at("dy"), 0});
            if (!copy)
                return copy.failure();
            const auto names = naming::copied(in.body->faces, in.step.id, std::to_string(x) + "," + std::to_string(y));
            const auto made = kernel::combine_traced(kernel::Boolean::join, all.shape, *copy);
            if (!made)
                return made.failure();
            all = {made->shape, naming::follow(made->faces, {&all.faces, &names})};
        }
    return all;
}

Result<Solid> nameless(const Inputs &in) {
    const auto tool = kernel::extrude_traced({{kernel::Circle{{0, 0}, 3}}, {}, {{0, 0, -1}}}, {0, 0, 1}, 1000);
    if (!tool)
        return tool.failure();
    return apply(in, "cut", tool->shape, naming::FaceNames(tool->faces.size()));
}

std::string number(double value) {
    std::ostringstream text;
    text.precision(17);
    text << value;
    return text.str();
}

eval::Step step(const std::string &type, const std::string &called, int number) {
    auto name = called + " " + std::to_string(number);
    name[0] = static_cast<char>(name[0] - 'a' + 'A');
    return {called + "-" + std::to_string(number), name, type, {}, {}};
}

} // namespace

const eval::Registry &types() {
    static const eval::Registry all = [] {
        auto result = eval::registry();
        result["outline"] = {1, &outline_step};
        result["hole"] = {1, &hole_step};
        result["fillet"] = {1, [](const Inputs &in) { return edge_step(in, true); }};
        result["chamfer"] = {1, [](const Inputs &in) { return edge_step(in, false); }};
        result["pattern"] = {1, &pattern_step};
        result["user"] = {1, [](const Inputs &in) -> Result<Solid> { return *in.body; }};
        result["teststep"] = {1, &nameless};
        return result;
    }();
    return all;
}

std::vector<std::string> features() {
    std::vector<std::string> result;
    for (const auto &[name, type] : types())
        if (name != "user" && name != "teststep")
            result.push_back(name);
    return result;
}

std::string drawn(const std::vector<Corner> &corners) {
    std::string text;
    for (const auto &corner : corners) {
        text += (text.empty() ? "" : ";") + corner.id + " " + number(corner.x) + " " + number(corner.y);
        for (const double one : corner.bulge)
            text += " " + number(one);
    }
    return text;
}

std::vector<Corner> rectangle(double x, double y, double width, double depth) {
    return {{"line-1", x, y}, {"line-2", x + width, y}, {"line-3", x + width, y + depth}, {"line-4", x, y + depth}};
}

std::vector<Corner> rounded(double x, double y, double width, double depth, double radius) {
    const double r = radius, w = x + width, d = y + depth, in = r * (1 - std::sqrt(0.5));
    return {{"line-1", x + r, y}, {"arc-1", w - r, y, {w - in, y + in}}, {"line-2", w, y + r}, {"arc-2", w, d - r, {w - in, d - in}},
            {"line-3", w - r, d}, {"arc-3", x + r, d, {x + in, d - in}}, {"line-4", x, d - r}, {"arc-4", x, y + r, {x + in, y + in}}};
}

std::vector<Corner> circle(double x, double y, double radius) { return {{"circle-1", x, y, {radius}}}; }

eval::Step outline(int number, const std::vector<Corner> &corners, double z, double height, const std::string &how,
                   const std::vector<std::vector<Corner>> &holes) {
    auto result = step("outline", "extrude", number);
    result.values = {{"z", z}, {"height", height}};
    std::vector<std::string> ids;
    for (const auto &corner : corners)
        ids.push_back(corner.id);
    result.references = {{"how", how}, {"outline-0", drawn(corners)}, {"region", naming::region(ids)}};
    for (std::size_t i = 0; i < holes.size(); ++i)
        result.references["outline-" + std::to_string(i + 1)] = drawn(holes[i]);
    return result;
}

eval::Step hole(int number, double x, double y, double top, double radius, double depth) {
    auto result = step("hole", "hole", number);
    result.values = {{"x", x}, {"y", y}, {"top", top}, {"radius", radius}, {"depth", depth}};
    return result;
}

eval::Step pattern(int number, double nx, double ny, double dx, double dy) {
    auto result = step("pattern", "pattern", number);
    result.values = {{"nx", nx}, {"ny", ny}, {"dx", dx}, {"dy", dy}};
    return result;
}

eval::Step picking(const std::string &type, int number, std::vector<naming::Reference> picks, double size) {
    auto result = step(type, type, number);
    if (size > 0)
        result.values = {{"size", size}};
    result.picks = std::move(picks);
    return result;
}

namespace {

/** The pieces from each corner to the next, as model_shapes reads them; `open` leaves out the piece from the last to the first. */
std::string pieces(const std::vector<Corner> &corners, bool open) {
    std::string text;
    const auto count = open ? corners.size() - 1 : corners.size();
    for (std::size_t i = 0; i < count; ++i) {
        const auto &from = corners[i], &to = corners[(i + 1) % corners.size()];
        text += (text.empty() ? R"({"id":")" : R"(,{"id":")") + from.id + "\",";
        if (from.bulge.size() == 1)
            text += R"("circle":[)" + number(from.x) + "," + number(from.y) + "," + number(from.bulge[0]) + "]}";
        else if (from.bulge.size() == 2)
            text += R"("arc":[)" + number(from.x) + "," + number(from.y) + "," + number(from.bulge[0]) + "," + number(from.bulge[1]) + "," +
                    number(to.x) + "," + number(to.y) + "]}";
        else
            text += R"("line":[)" + number(from.x) + "," + number(from.y) + "," + number(to.x) + "," + number(to.y) + "]}";
    }
    return "[" + text + "]";
}

std::string region_of(const std::vector<Corner> &corners) {
    std::vector<std::string> ids;
    for (const auto &corner : corners)
        ids.push_back(corner.id);
    return R"([{"name":")" + naming::region(ids) + R"(","outlines":[)" + pieces(corners, false) + "]}]";
}

std::string top_at(double z) { return R"({"normal":[0,0,1],"origin":[0,0,)" + number(z) + R"(],"x":[1,0,0]})"; }

} // namespace

eval::Step revolve(int number, const std::vector<Corner> &corners, double angle, const std::string &how) {
    auto result = step("revolve", "revolve", number);
    result.values = {{"angle", angle}};
    result.references = {{"axis", "[0,0,0,1]"},
                         {"operation", how},
                         {"plane", R"({"normal":[0,-1,0],"origin":[0,0,0],"x":[1,0,0]})"},
                         {"regions", region_of(corners)}};
    return result;
}

eval::Step sweep(int number, double diameter, const std::vector<Corner> &path, double z, const std::string &how) {
    auto result = step("sweep", "sweep", number);
    result.values = {{"diameter", diameter}};
    result.references = {{"operation", how}, {"path", pieces(path, true)}, {"path.plane", top_at(z)}};
    return result;
}

eval::Step loft(int number, const std::vector<std::pair<std::vector<Corner>, double>> &profiles, const std::string &how) {
    auto result = step("loft", "loft", number);
    result.values = {{"profiles", static_cast<double>(profiles.size())}, {"guides", 0}};
    result.references = {{"operation", how}};
    for (std::size_t i = 0; i < profiles.size(); ++i) {
        const auto name = "profile-" + std::to_string(i + 1);
        result.references[name] = region_of(profiles[i].first);
        result.references[name + ".plane"] = top_at(profiles[i].second);
    }
    return result;
}

eval::Step edge_profile(int number, const std::vector<Corner> &corners, const std::vector<std::string> &edges, const std::string &how) {
    auto result = step("edge_profile", "edge_profile", number);
    std::string paths;
    for (const auto &edge : edges)
        paths += (paths.empty() ? "[\"" : ",\"") + edge + "\"";
    result.references = {{"operation", how}, {"edgesBody", "extrude-1"}, {"edges", paths + "]"}, {"regions", region_of(corners)}};
    if (how != "new_body")
        result.references["body"] = "extrude-1";
    return result;
}

naming::Reference face(const std::string &path, naming::Takes takes) { return {kernel::Part::face, path, {}, takes}; }

naming::Reference edge(const std::string &a, const std::string &b, naming::Takes takes) {
    return {kernel::Part::edge, naming::join({a, b}), {}, takes};
}

naming::Reference corner(const std::string &a, const std::string &b, const std::string &c) {
    return {kernel::Part::corner, naming::join({a, b, c}), {}, naming::Takes::one};
}

std::string cap(const std::string &step, const char *end) { return step + "/region(line-1,line-2,line-3,line-4)/" + end; }

eval::BodyReport build(const std::vector<eval::Step> &all, eval::Cache &cache, bool renew, const naming::Resolver &resolve) {
    eval::How how{cache, types()};
    how.renew = renew;
    how.resolve = resolve;
    const auto results = eval::evaluate({{{all.front().id, "part-1", all}}}, how);
    return results->bodies.front();
}

naming::Index index_of(const eval::BodyReport &body) {
    if (!body.solid)
        throw std::runtime_error("The body has no shape.");
    const auto index = naming::Index::of(body.solid->shape, {body.solid, &body.solid->faces});
    if (!index)
        throw std::runtime_error(index.failure().reason);
    return *index;
}

void note(std::vector<eval::Step> &all, const eval::BodyReport &rebuilt) {
    if (!rebuilt.up_to_date)
        return;
    for (std::size_t s = 0; s < all.size(); ++s)
        for (std::size_t i = 0; i < all[s].picks.size(); ++i)
            if (const auto &now = rebuilt.steps[s].picks[i].now)
                all[s].picks[i].seen = now;
}

} // namespace steps
