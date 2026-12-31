// Pulleys of the library on a frame, a carriage that slides beside them and the belt between, for the tests of belt drives.
#pragma once

#include "core/assembly/belt_drive.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/rail_end.h"
#include "core/assembly/shelf_parts.h"

#include "../library/library_work.h"
#include "../link_work.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace belt_work {

using link_work::in_quotes;
using link_work::number;
using link_work::number_of;
using link_work::text_of;
using mate_work::shifted;
using mate_work::turned;

/** A part of the library as commands take it. */
inline std::string shelf(const std::string &id, const std::string &size = {}, const std::string &settings = {}) {
    return R"({"file":)" + json::write(json::Value{library_work::builtin(id).text}) + (size.empty() ? "" : R"(,"size":)" + in_quotes(size)) +
           (settings.empty() ? "" : R"(,"settings":)" + settings) + "}";
}

/** The number of a member of a member: `within(shown, "belt", "loop")`. */
inline double within(const json::Value &of, const char *name, const char *inner) { return number_of(*of.member(name), inner); }
inline std::string text_within(const json::Value &of, const char *name, const char *inner) { return text_of(*of.member(name), inner); }
/** The remarks of a view or a belt as one text. */
inline std::string remarks(const json::Value &of) {
    std::string all;
    for (const auto &one : *of.member("remarks")->as<json::Array>())
        all += *one.as<std::string>() + "\n";
    return all;
}

struct Drive {
    std::unique_ptr<link_work::Machine> bench = std::make_unique<link_work::Machine>();
    std::string frame = bench->frame, pulley, idler, carriage, turning, sliding;

    std::string shelf_part(const std::string &id, const std::string &size, const std::string &at, const std::string &settings = {}, const std::string &into = {}) {
        bench->act("insert_instance", R"({"library":)" + shelf(id, size, settings) + R"(,"at":)" + at + (into.empty() ? "" : R"(,"into":)" + in_quotes(into)) + "}");
        const auto all = bench->model().instances;
        for (auto one = all.rbegin(); one != all.rend(); ++one)
            if ((*one)->parent == into)
                return (*one)->id;
        throw std::runtime_error("no instance of " + id);
    }
    /** A joint between two placed parts where they stand, about or along an axis through the origin of the moving one. */
    std::string hinge(assembly::solver::Type type, const std::string &still, const std::string &moving, const kernel::Vec3 &axis = {0, 0, 1}, const std::string &parent = {}) {
        auto changed = bench->model();
        assembly::Mate joint{.id = "mate-" + std::to_string(900 + changed.mates.size()), .parent = parent, .type = type,
                             .still = assembly::End{.place = still}, .moving = assembly::End{.place = moving}};
        const auto stands = *assembly::stands_in(changed, parent, moving);
        const auto frame = assembly::motion_of(assembly::frame_of(stands.shift, axis, {axis.y, axis.z, axis.x}));
        joint.moving.frame = assembly::at_of(kernel::then(frame, assembly::back(stands)));
        joint.still.frame = assembly::at_of(kernel::then(frame, assembly::back(*assembly::stands_in(changed, parent, still))));
        changed.mates.push_back(std::make_shared<const assembly::Mate>(joint));
        bench = std::make_unique<link_work::Machine>(std::move(changed));
        return joint.id;
    }

    /** The motor's pulley at (100, 100) with its belt at a height of 40, and an idler this far from it along x. */
    void wheels(double apart, const std::string &teeth = "20 teeth", double higher = 0) {
        pulley = shelf_part("gt2-pulley", teeth, shifted(100, 100, 30));
        turning = hinge(assembly::solver::Type::revolute, frame, pulley);
        idler = shelf_part("gt2-idler", "20 teeth", shifted(100 + apart, 100, 35.5 + higher));
    }
    /** A carriage that slides along x above the lower of the two runs. */
    void slider(double x = 300) {
        carriage = bench->place(bench->box("Carriage", 40, 40, 10), shifted(x, 70, 46.5));
        sliding = hinge(assembly::solver::Type::slider, frame, carriage, {1, 0, 0});
    }
    std::string wish(const std::string &more) const { return R"({"pulley":)" + in_quotes(pulley) + R"(,"idlers":[)" + in_quotes(idler) + "]" + (more.empty() ? "" : "," + more) + "}"; }
    std::string clamped() const { return R"("clamp":)" + in_quotes(carriage) + R"(,"clamp_part":)" + shelf("gt2-belt-clamp"); }
    /** Fixes a part to the end of a rail where it stands, so that it goes along with that. */
    void fix_to_end(const std::string &rail, const std::string &which, const std::string &moving) {
        auto changed = bench->model();
        const auto ends = assembly::rail_ends(changed, "", rail);
        const auto end = std::ranges::find(ends, which, &assembly::RailEnd::name);
        auto face = *assembly::end_face(changed, core::attach::bodies_of(changed), "", rail, *end);
        const auto stands = kernel::then(assembly::motion_of(face.frame), *assembly::stands_in(changed, "", rail));
        assembly::Mate joint{.id = "mate-" + std::to_string(900 + changed.mates.size()), .type = assembly::solver::Type::fastened, .still = std::move(face),
                             .moving = assembly::End{.place = moving}};
        joint.offset = assembly::at_of(kernel::then(*assembly::stands_in(changed, "", moving), assembly::back(stands)));
        changed.mates.push_back(std::make_shared<const assembly::Mate>(joint));
        bench = std::make_unique<link_work::Machine>(std::move(changed));
    }
    link_work::Machine *operator->() const { return bench.get(); }
    /** The ID of the link. */
    std::string belt(const std::string &more) {
        bench->act("add_belt_drive", wish(more));
        return bench->model().links.back()->id;
    }
    json::Value plan(const std::string &more) const { return bench->apart("belt_plan", R"({"type":"add_belt_drive","args":)" + wish(more) + "}"); }
};

} // namespace belt_work
