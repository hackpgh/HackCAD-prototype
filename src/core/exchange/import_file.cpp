#include "core/exchange/import_file.h"

#include "core/eval/evaluator.h"
#include "core/eval/kept_mesh.h"
#include "core/eval/key.h"
#include "core/exchange/mesh_file.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::exchange {
namespace {

/** The share of the work that is reading; the rest is checking the shapes. */
constexpr double READING = 0.7;

/** The box round some points. */
struct Box {
    std::array<double, 3> low{std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()};
    std::array<double, 3> high{-low[0], -low[1], -low[2]};

    void add(const std::array<double, 3> &point) {
        for (std::size_t i = 0; i < 3; ++i) {
            low[i] = std::min(low[i], point[i]);
            high[i] = std::max(high[i], point[i]);
        }
    }
    json::Value size() const {
        json::Object result;
        for (std::size_t i = 0; i < 3; ++i)
            result.emplace(std::string(1, "xyz"[i]), json::Value{high[i] >= low[i] ? high[i] - low[i] : 0});
        return {std::move(result)};
    }
};

std::array<double, 3> numbers(const kernel::Vec3 &v) { return {v.x, v.y, v.z}; }
json::Value count(std::size_t number) { return {static_cast<double>(number)}; }

/** The ending of a name in small letters, without the point. */
std::string ending(const std::string &name) {
    const auto dot = name.rfind('.');
    std::string result = dot == std::string::npos ? "" : name.substr(dot + 1);
    std::transform(result.begin(), result.end(), result.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
    return result;
}

/** What a part is called that the file gives no name. */
std::string stem(const std::string &name) {
    const auto dot = name.rfind('.');
    return dot == std::string::npos || dot == 0 ? name : name.substr(0, dot);
}

json::Value place(const kernel::Motion &at) {
    json::Array result;
    for (const double number : at.turn)
        result.push_back({number});
    for (const double number : numbers(at.shift))
        result.push_back({number});
    return {std::move(result)};
}

/** Adds the triangles of a shape at one place, as long as there is room for them. */
void add_triangles(eval::KeptMesh &to, const kernel::Mesh &mesh, const kernel::Motion &at) {
    if (to.triangles.size() + mesh.triangles.size() > MOST_TRIANGLES)
        return;
    const auto first = static_cast<std::uint32_t>(to.points.size());
    for (const auto &point : mesh.points) {
        const auto moved = kernel::applied(at, point.position);
        to.points.push_back({static_cast<float>(moved.x), static_cast<float>(moved.y), static_cast<float>(moved.z)});
    }
    for (const auto &triangle : mesh.triangles)
        to.triangles.push_back({triangle.points[0] + first, triangle.points[1] + first, triangle.points[2] + first});
}

/** A body of a STEP file as it will be in the project: its text read back, and its triangles. */
struct Checked {
    std::string hash;
    bool closed = false;
    kernel::Shape shape;
    kernel::Mesh mesh;
};

/** An object with one member changed. */
json::Value with(const json::Value &object, const char *name, json::Value value) {
    auto members = *object.as<json::Object>();
    members.insert_or_assign(name, std::move(value));
    return {std::move(members)};
}

/**
 * The bytes of a file in Latin-1 as UTF-8. Some programs write the names of a STEP file like this, and the kernel
 * would read each such letter and the ones after it as one wrong letter.
 */
std::string from_latin_1(std::string_view bytes) {
    std::string text;
    text.reserve(bytes.size() + bytes.size() / 16);
    for (const char byte : bytes) {
        const unsigned value = static_cast<unsigned char>(byte);
        if (value < 0x80) {
            text += byte;
        } else {
            text += static_cast<char>(0xC0 | value >> 6);
            text += static_cast<char>(0x80 | (value & 0x3F));
        }
    }
    return text;
}

std::variant<json::Value, Refusal> read_step_file(const std::string &name, std::string_view bytes, const kernel::Watch &watch) {
    bool stopped = false;
    const auto tell = [&](double done) { return stopped = stopped || (watch && watch(done)); };
    const std::string changed = json::is_utf8(bytes) ? std::string{} : from_latin_1(bytes);
    const auto file = kernel::read_step(changed.empty() ? bytes : changed, [&](double done) { return tell(done * READING); });
    if (stopped)
        return Refusal{""};
    if (!file)
        return Refusal{file.failure().reason};
    json::Object shapes;
    std::vector<Checked> bodies;
    for (std::size_t i = 0; i < file->bodies.size(); ++i) {
        if (tell(READING + (1 - READING) * static_cast<double>(i) / static_cast<double>(file->bodies.size())))
            return Refusal{""};
        auto text = kernel::shape_text(file->bodies[i].shape);
        if (!text)
            return Refusal{text.failure().reason};
        const auto kept = kernel::kept_shape(*text);
        if (!kept)
            return Refusal{"A shape in this file does not fit together well enough to be kept in a project."};
        auto mesh = kernel::tessellate(kept->shape, eval::SCREEN_CHORD, eval::SCREEN_ANGLE);
        if (!mesh)
            return Refusal{mesh.failure().reason};
        auto hash = eval::text_of(eval::sha256(*text));
        shapes.insert_or_assign(hash, json::Value{*text});
        bodies.push_back({.hash = std::move(hash), .closed = kept->closed, .shape = kept->shape, .mesh = *std::move(mesh)});
    }
    Box box;
    eval::KeptMesh preview;
    std::vector<json::Array> by_product(file->products.size());
    std::vector<std::size_t> order;
    for (const auto &one : file->places) {
        if (tell(1))
            return Refusal{""};
        const auto &body = bodies.at(one.body);
        const auto product = file->bodies[one.body].product;
        json::Object made{{"kind", {std::string(body.closed ? "solid" : "surface")}}, {"data", {body.hash}}, {"at", place(one.at)}};
        if (!one.name.empty())
            made.emplace("name", json::Value{one.name});
        if (const auto &colour = one.colour.empty() ? file->bodies[one.body].colour : one.colour; !colour.empty())
            made.emplace("colour", json::Value{colour});
        if (by_product.at(product).empty())
            order.push_back(product);
        by_product[product].push_back({std::move(made)});
        const auto moved = kernel::placed(body.shape, one.at);
        if (!moved)
            return Refusal{moved.failure().reason};
        if (const auto size = kernel::bounding_box(moved->shape)) {
            box.add(numbers(size->low));
            box.add(numbers(size->high));
        }
        add_triangles(preview, body.mesh, one.at);
    }
    json::Array parts;
    for (const auto product : order)
        parts.push_back({json::Object{{"name", {file->products[product].empty() ? stem(name) : file->products[product]}},
                                      {"bodies", {std::move(by_product[product])}}}});
    if (parts.empty() || preview.triangles.empty())
        return Refusal{"It has no bodies."};
    return json::Value{json::Object{{"file", {name}},
                                    {"format", {std::string("step")}},
                                    {"parts", {std::move(parts)}},
                                    {"shapes", {std::move(shapes)}},
                                    {"preview", {eval::mesh_text(preview)}},
                                    {"size", box.size()},
                                    {"unit", {1.0}},
                                    {"faces", count(file->faces)},
                                    {"failed", count(file->failed)},
                                    {"triangles", count(0)}}};
}

std::variant<json::Value, Refusal> read_mesh_file(const std::string &name, const std::string &format, std::string_view bytes, const kernel::Watch &watch) {
    bool stopped = false;
    const auto tell = [&](double done) { return stopped = stopped || (watch && watch(done * 0.9)); };
    auto read = format == "stl" ? read_stl(bytes, tell) : format == "obj" ? read_obj(bytes, tell) : read_3mf(bytes, tell);
    if (stopped)
        return Refusal{""};
    if (auto *refusal = std::get_if<Refusal>(&read))
        return std::move(*refusal);
    auto &mesh = std::get<MeshFile>(read);
    Box box;
    for (const auto &triangle : mesh.triangles)
        for (const auto corner : triangle)
            box.add({mesh.points[corner][0], mesh.points[corner][1], mesh.points[corner][2]});
    const auto triangles = mesh.triangles.size();
    auto text = eval::mesh_text({.points = std::move(mesh.points), .triangles = std::move(mesh.triangles)});
    const auto hash = eval::text_of(eval::sha256(text));
    json::Object body{{"kind", {std::string("mesh")}}, {"data", {hash}}, {"at", place({})}};
    json::Object result{
        {"file", {name}},
        {"format", {format}},
        {"parts", {json::Array{{json::Object{{"name", {stem(name)}}, {"bodies", {json::Array{{std::move(body)}}}}}}}}},
        {"shapes", {json::Object{{hash, {std::move(text)}}}}},
        {"size", box.size()},
        {"faces", count(0)},
        {"failed", count(0)},
        {"triangles", count(triangles)}};
    if (mesh.unit)
        result.emplace("unit", json::Value{*mesh.unit});
    return json::Value{std::move(result)};
}

} // namespace

std::variant<json::Value, Refusal> read_import_file(const std::string &name, std::string_view bytes, const kernel::Watch &watch) {
    const auto end = ending(name);
    if (end != "step" && end != "stp" && end != "stl" && end != "obj" && end != "3mf")
        return Refusal{"HackCAD reads STEP, STL, OBJ and 3MF files."};
    if (bytes.empty())
        return Refusal{"The file is empty."};
    return end == "step" || end == "stp" ? read_step_file(name, bytes, watch) : read_mesh_file(name, end, bytes, watch);
}

json::Value report_of(const json::Value &import) {
    json::Object result;
    for (const char *name : {"file", "format", "size", "unit", "faces", "failed", "triangles"})
        if (const auto *value = import.member(name))
            result.emplace(name, *value);
    const auto &parts = *import.member("parts")->as<json::Array>();
    std::size_t bodies = 0, surfaces = 0;
    for (const auto &part : parts)
        for (const auto &body : *part.member("bodies")->as<json::Array>()) {
            ++bodies;
            if (*body.member("kind")->as<std::string>() == "surface")
                ++surfaces;
        }
    result.emplace("parts", count(parts.size()));
    result.emplace("bodies", count(bodies));
    result.emplace("surfaces", count(surfaces));
    return {std::move(result)};
}

std::variant<kernel::Mesh, Refusal> preview_of(const json::Value &import, double scale) {
    const auto *text = import.member("preview");
    if (!text) // a mesh is its own preview
        for (const auto &[hash, shape] : *import.member("shapes")->as<json::Object>())
            text = &shape;
    const auto mesh = text ? eval::mesh_from_text(*text->as<std::string>()) : std::nullopt;
    if (!mesh)
        return Refusal{"The import is damaged."};
    return eval::drawn_mesh(*mesh, scale, {});
}

json::Value command_of(const json::Value &import, const std::string &as, double scale) {
    auto parts = *import.member("parts")->as<json::Array>();
    if (scale != 1)
        for (auto &part : parts) {
            json::Array bodies;
            for (const auto &body : *part.member("bodies")->as<json::Array>())
                bodies.push_back(*body.member("kind")->as<std::string>() == "mesh" ? with(body, "scale", {scale}) : body);
            part = with(part, "bodies", {std::move(bodies)});
        }
    return {json::Object{{"file", *import.member("file")}, {"as", {as}}, {"parts", {std::move(parts)}}, {"shapes", *import.member("shapes")}}};
}

} // namespace core::exchange
