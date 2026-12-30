// Boxes in parts of their own, placed in the assembly and joined, for the tests of its joints.
#pragma once

#include "core/assembly/assembly.h"
#include "core/assembly/instances.h"
#include "core/assembly/mates.h"
#include "core/schema.h"

#include "assembly_work.h"
#include "params_fixtures.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace mate_work {

using params_fixtures::refusal;
using params_fixtures::run;

inline std::string in_quotes(const std::string &text) { return "\"" + text + "\""; }

/** A place turned about z and then shifted, as a command takes it. */
inline std::string turned(double degrees, double x, double y, double z) {
    const double turn = degrees * 3.14159265358979323846 / 180;
    char text[320];
    std::snprintf(text, sizeof text, "[%.17g,%.17g,0,%.17g,%.17g,0,0,0,1,%.17g,%.17g,%.17g]", std::cos(turn), -std::sin(turn), std::sin(turn), std::cos(turn), x, y, z);
    return text;
}
inline std::string shifted(double x, double y, double z) { return turned(0, x, y, z); }

struct Bench : core::Session {
    explicit Bench(core::Model model = {}) : core::Session(core::Project{std::move(model), nullptr}) {}

    core::Model model() const { return *document().snapshot(); }
    void act(const std::string &type, const std::string &args) { run(*this, commands::make(type, args)); }
    std::string refused(const std::string &type, const std::string &args) { return refusal(*this, commands::make(type, args)); }

    /** A part with one box of this size, a corner at its origin; its ID. */
    std::string box(const std::string &name, double width, double depth, double height) {
        run(*this, commands::part(name));
        const auto part = model().parts.back()->id;
        run(*this, commands::extrude(part, width, depth, height));
        return part;
    }
    /** Places a part; the ID of the instance. */
    std::string place(const std::string &part, const std::string &at = shifted(0, 0, 0)) {
        act("insert_instance", R"({"part":)" + in_quotes(part) + R"(,"at":)" + at + "}");
        return model().instances.back()->id;
    }

    /** A side of the box of an instance: `line-1/side` looks to -y, 2 to +x, 3 to +y, 4 to -x; or `end`, the top, or `start`. */
    std::string side(const std::string &instance, const std::string &which) const { return pick(instance, "face", {which}); }
    /** An edge between two of them. */
    std::string edge(const std::string &instance, const std::string &one, const std::string &other) const { return pick(instance, "edge", {one, other}); }
    std::string corner(const std::string &instance, const std::string &one, const std::string &other, const std::string &third) const {
        return pick(instance, "corner", {one, other, third});
    }
    static std::string whole(const std::string &instance) { return R"({"place":)" + in_quotes(instance) + "}"; }

    std::string pick(const std::string &instance, const std::string &on, std::vector<std::string> names) const {
        const auto snapshot = document().snapshot();
        const auto found = assembly::find(*snapshot, instance.substr(instance.rfind('/') + 1));
        for (const auto &part : snapshot->parts)
            if (part->id == found->source) {
                const auto feature = part->features.front()->id;
                for (auto &name : names)
                    name = feature + "/" + (name == "end" || name == "start" ? "region(line-1,line-2,line-3,line-4)/" + name : name + "/side");
                std::ranges::sort(names);
                std::string path;
                for (const auto &name : names)
                    path += (path.empty() ? "" : "+") + name;
                return R"({"place":)" + in_quotes(instance) + R"(,"on":)" + in_quotes(on) + R"(,"name":{"feature":)" + in_quotes(feature) + R"(,"path":)" + in_quotes(path) + "}}";
            }
        throw std::runtime_error("no part for " + instance);
    }

    /** Joins two picks; the ID of the joint. */
    std::string join(const std::string &type, const std::string &still, const std::string &moving, const std::string &more = {}) {
        act("add_mate", joint(type, still, moving, more));
        return model().mates.empty() ? std::string() : model().mates.back()->id;
    }
    static std::string joint(const std::string &type, const std::string &still, const std::string &moving, const std::string &more = {}) {
        return R"({"type":)" + in_quotes(type) + R"(,"still":)" + still + R"(,"moving":)" + moving + more + "}";
    }
    void drag(const std::string &instance, double x, double y, double z, const std::string &more = {}) {
        act("move_instances", R"({"instances":[)" + in_quotes(instance) + R"(],"by":)" + shifted(x, y, z) + more + "}");
    }

    kernel::Motion at(const std::string &instance) const { return assembly::motion_of(assembly::find(*document().snapshot(), instance)->at); }
    kernel::Vec3 origin(const std::string &instance) const { return at(instance).shift; }
    assembly::Mate mate(const std::string &id) const { return *assembly::find_mate(*document().snapshot(), id); }

    json::Value look(const std::string &view, const std::string &args = "{}") const { return assembly_work::look(*this, view, *json::parse(args)); }
    /** A view that is read beside the document. */
    json::Value apart(const std::string &view, const std::string &args = "{}") const {
        for (const auto &one : assembly::apart_views())
            if (one.name == view) {
                const auto result = one.read(*document().snapshot(), *json::parse(args), [] { return false; });
                EXPECT_EQ(schema::check(result, *schema::definition("view:" + view)).value_or(""), "") << json::write(result);
                return result;
            }
        throw std::runtime_error("no view " + view);
    }
    /** What the view `mates` says of one. */
    json::Value shown(const std::string &id) const {
        const auto all = look("mates");
        for (const auto &one : *all.member("mates")->as<json::Array>())
            if (assembly_work::text_of(one, "id") == id)
                return one;
        throw std::runtime_error("no joint " + id);
    }
    double ways(const std::string &instance) const {
        const auto all = look("mates");
        for (const auto &one : *all.member("free")->as<json::Array>())
            if (assembly_work::text_of(one, "instance") == instance)
                return assembly_work::number_of(one, "ways");
        return -1;
    }
};

} // namespace mate_work
