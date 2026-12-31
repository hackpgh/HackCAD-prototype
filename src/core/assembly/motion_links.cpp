#include "core/assembly/motion_links.h"

#include "core/assembly/belt_drive.h"
#include "core/assembly/instances.h"
#include "core/command_support.h"
#include "core/eval/model_gears.h"
#include "core/eval/model_library.h"
#include "core/library/build.h"
#include "core/library/part.h"
#include "core/params/names.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Model;
using kernel::Motion;
using kernel::Vec3;
using solver::Type;
using Values = std::map<std::string, double, std::less<>>;

constexpr double SAME_RATIO = 1e-9; ///< Of the ratio: what differs by less is a rounding.
constexpr double HELD = 1e-6;       ///< mm and degrees.

template <typename T> std::shared_ptr<const T> with_id(const std::vector<std::shared_ptr<const T>> &all, std::string_view id) {
    const auto found = std::ranges::find_if(all, [id](const auto &one) { return one->id == id; });
    return found == all.end() ? nullptr : *found;
}

/** The movement of a joint that a link of a kind can drive. */
std::optional<std::size_t> driven_freedom(LinkKind kind, Type type) {
    const bool gears = kind == LinkKind::gears, screw = kind == LinkKind::screw;
    if (type == Type::revolute)
        return gears || kind == LinkKind::belt ? std::optional<std::size_t>(0) : std::nullopt;
    if (type == Type::cylindrical)
        return gears ? freedom_named(type, "turn") : screw ? freedom_named(type, "travel") : std::nullopt;
    return type == Type::slider && !gears ? std::optional<std::size_t>(0) : std::nullopt;
}

Vec3 along(const Motion &frame) { return {frame.turn[2], frame.turn[5], frame.turn[8]}; }
double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

/** The frame of the still end of a joint in the axes of its sub-assembly. */
Motion axis_of(const Model &model, const Mate &mate) {
    const auto there = reached(model, mate.parent, mate.still.place);
    const auto body = find(model, mate.still.body());
    if (!there || !body)
        return {};
    return kernel::then(motion_of(mate.still.frame), kernel::then(there->in_body, motion_of(body->at)));
}

/** Whether both joints count their movements from the part that they share, or both the other way: 1, else -1. */
double sides(const Mate &one, const Mate &other) {
    const bool crossed = one.still.body() == other.moving.body() || one.moving.body() == other.still.body();
    return crossed && one.still.body() != other.still.body() ? -1 : 1;
}

bool opposed(const Model &model, LinkKind kind, const Mate &driver, const Mate &driven, bool turns) {
    if (driver.id == driven.id)
        return false; // a right-handed screw
    const auto one = axis_of(model, driver), other = axis_of(model, driven);
    const auto turn = along(one), way = along(other);
    const double same = sides(driver, driven) * dot(turn, way);
    if (turns)
        return kind == LinkKind::gears ? same > 0 : same < 0; // wheels in mesh turn against each other, a belt turns both alike
    if (kind == LinkKind::screw)
        return same > 0; // the nut of a right-handed screw comes towards who turns the screw clockwise
    // The rim of the wheel, where it is nearest to what slides, takes it along.
    const Vec3 to{other.shift.x - one.shift.x, other.shift.y - one.shift.y, other.shift.z - one.shift.z};
    const Vec3 rim{turn.y * to.z - turn.z * to.y, turn.z * to.x - turn.x * to.z, turn.x * to.y - turn.y * to.x};
    return sides(driver, driven) * dot(rim, way) < -1e-9;
}

/** The parts at the ends of a joint, the moving one first. */
std::vector<std::shared_ptr<const core::Part>> parts_at(const Model &model, const std::string &id) {
    std::vector<std::shared_ptr<const core::Part>> all;
    if (const auto mate = find_mate(model, id))
        for (const auto *end : {&mate->moving, &mate->still})
            if (const auto there = reached(model, mate->parent, end->place))
                if (const auto part = with_id(model.parts, there->instance->source))
                    all.push_back(part);
    return all;
}

std::string param(const core::Feature &feature, const char *name) {
    const auto found = feature.params.find(name);
    const auto *text = found == feature.params.end() ? nullptr : found->second.as<std::string>();
    return text ? *text : std::string();
}

/** The parameters of a part, and the settings of the library parts in it, as they are worked out. */
Values values_of(const Model &model, const core::Part &part) {
    Values all;
    for (const auto &one : model.parameters)
        if (const auto *value = std::get_if<core::params::Quantity>(&one->value); one->scope == part.id && value)
            all.emplace(one->name, value->value);
    std::optional<core::params::Names> names;
    for (const auto &feature : part.features) {
        if (feature->type == eval::model_gears::GEAR && !feature->suppressed) {
            const auto teeth = eval::model_gears::teeth_of(model, *feature);
            all.emplace("teeth", teeth.count);
            all.emplace("module", teeth.module);
        }
        if (feature->type != "library_part" || feature->suppressed)
            continue;
        const auto kept = model.library.find(param(*feature, "part"));
        if (kept == model.library.end() || !kept->second)
            continue;
        const auto read = library::read_part(*kept->second, library::Origin::project);
        const auto *its = std::get_if<library::Part>(&read);
        if (!its)
            continue;
        if (!names)
            names.emplace(model);
        library::Settings settings;
        constexpr std::string_view SETTING = "set.";
        for (const auto &[field, formula] : feature->formulas) {
            std::string problem;
            if (field.starts_with(SETTING))
                if (auto value = eval::model_library::setting_value(*names, part.id, formula, problem))
                    settings.emplace(field.substr(SETTING.size()), std::move(*value));
        }
        const auto worked_out = library::values_of(*its, param(*feature, "size"), settings);
        if (const auto *values = std::get_if<Values>(&worked_out))
            all.insert(values->begin(), values->end());
    }
    return all;
}

/** What parts state, each part read once. */
class Stated {
  public:
    explicit Stated(const Model &model) : model_(model) {}

    /** The first value above 0 of this name at a joint; with `beside`, only of a part that states that too. */
    std::optional<double> at(const std::string &mate, std::string_view name, std::string_view beside = {}) {
        for (const auto &part : parts_at(model_, mate)) {
            const auto &values = of(*part);
            const auto found = values.find(name);
            if (found != values.end() && found->second > 0 && (beside.empty() || values.contains(beside)))
                return found->second;
        }
        return std::nullopt;
    }

    std::optional<double> size(const MotionLink &link, LinkSize which) {
        const auto &driver = link.drivers.front();
        switch (which) {
        case LinkSize::teeth:
            return at(driver, "teeth");
        case LinkSize::driven_teeth:
            return at(link.driven, "teeth");
        case LinkSize::pitch: // `pitch` alone is that of the holes of a rail
            return at(driver, "pitch", "teeth");
        case LinkSize::module:
            return at(driver, "module");
        case LinkSize::lead:
            break;
        }
        for (const auto &mate : {driver, link.driven}) {
            if (const auto lead = at(mate, "lead"))
                return lead;
            const auto pitch = at(mate, "pitch", "starts"), starts = at(mate, "starts", "pitch");
            if (pitch && starts)
                return *pitch * *starts;
        }
        return std::nullopt;
    }

  private:
    const Values &of(const core::Part &part) {
        const auto found = read_.find(part.id);
        return found != read_.end() ? found->second : read_.emplace(part.id, values_of(model_, part)).first->second;
    }

    const Model &model_;
    std::map<std::string, Values, std::less<>> read_;
};

bool take(Stated &stated, MotionLink &link) {
    bool changed = false;
    for (std::size_t i = 0; i < LINK_SIZES; ++i) {
        if (link.typed[i])
            continue;
        const auto value = stated.size(link, static_cast<LinkSize>(i));
        if (!value || *value == link.sizes[i])
            continue; // what its part no longer states stays as it was
        link.sizes[i] = *value;
        changed = true;
    }
    return changed;
}
bool take(Stated &stated, MotorDrive &drive) {
    const auto speed = drive.typed ? std::nullopt : stated.at(drive.mate, "speed");
    if (!speed || *speed == drive.speed)
        return false;
    drive.speed = *speed;
    return true;
}

void hold_offsets(const Model &model, MotionLink &link, const Joined &its) {
    const double at = find_mate(model, link.driven)->values[its.driven];
    link.offsets.clear();
    for (std::size_t i = 0; i < link.drivers.size(); ++i)
        link.offsets.push_back(at - per_degree(link, its.turns, i) * find_mate(model, link.drivers[i])->values[its.drivers[i]]);
}

/** The ratios of one link; `held` has its joints. */
void add_ratios(const Held &held, const MotionLink &link, const Joined &its, std::vector<solver::Ratio> &all) {
    const auto driven = held.link(link.driven);
    if (!driven)
        return;
    for (std::size_t i = 0; i < link.drivers.size(); ++i)
        if (const auto driver = held.link(link.drivers[i]))
            all.push_back({.driver = {*driver, its.drivers[i]}, .driven = {*driven, its.driven}, .per = per_degree(link, its.turns, i), .offset = link.offsets[i]});
}

/** The joints that go together with one, itself first. */
std::vector<std::string> together(const Model &model, const std::string &mate) {
    std::vector<std::string> all{mate};
    for (std::size_t i = 0; i < all.size(); ++i)
        for (const auto &link : model.links) {
            auto its = link->drivers;
            its.push_back(link->driven);
            if (std::ranges::find(its, all[i]) == its.end() || !joined(model, *link))
                continue;
            for (auto &id : its)
                if (std::ranges::find(all, id) == all.end())
                    all.push_back(std::move(id));
        }
    return all;
}

/** Changes the links of a model for which `edit` says so. */
template <typename Edit> void change_links(Model &model, const Edit &edit) {
    for (auto &link : model.links) {
        auto changed = *link;
        if (edit(changed))
            link = std::make_shared<const MotionLink>(std::move(changed));
    }
}

} // namespace

std::shared_ptr<const MotionLink> find_link(const Model &model, std::string_view id) { return with_id(model.links, id); }
std::shared_ptr<const MotorDrive> find_drive(const Model &model, std::string_view id) { return with_id(model.drives, id); }

std::optional<std::size_t> drive_freedom(Type type) {
    if (type == Type::slider)
        return 0;
    return type == Type::revolute || type == Type::cylindrical ? freedom_named(type, "turn") : std::nullopt;
}

std::optional<Joined> joined(const Model &model, const MotionLink &link) {
    const auto driven = find_mate(model, link.driven);
    const auto to = driven ? driven_freedom(link.kind, driven->type) : std::nullopt;
    if (!to)
        return std::nullopt;
    Joined result{.parent = driven->parent, .drivers = {}, .driven = *to, .turns = solver::is_turn(solver::freedoms(driven->type)[*to])};
    for (const auto &id : link.drivers) {
        const auto driver = find_mate(model, id);
        const auto from = driver && driver->type != Type::slider ? drive_freedom(driver->type) : std::nullopt;
        if (!from || driver->parent != driven->parent)
            return std::nullopt;
        result.drivers.push_back(*from);
    }
    return result;
}

std::string incomplete(const Model &model, const MotionLink &link) {
    auto all = link.drivers;
    all.push_back(link.driven);
    if (std::ranges::any_of(all, [&](const auto &id) { return !find_mate(model, id); }))
        return "A joint of this link is gone, so it moves nothing. Pick another joint or delete the link.";
    if (joined(model, link))
        return {};
    const auto &parent = find_mate(model, link.driven)->parent;
    if (std::ranges::any_of(all, [&](const auto &id) { return find_mate(model, id)->parent != parent; }))
        return "The joints of this link are no longer in one sub-assembly, so it moves nothing. Pick other joints or delete the link.";
    return "A joint of this link no longer has the movement it needs, so the link moves nothing. Change the joint, pick another one or delete the link.";
}

std::vector<solver::Ratio> ratios(const Model &model, const Held &held, const std::string &parent) {
    std::vector<solver::Ratio> all;
    for (const auto &link : model.links)
        if (const auto its = joined(model, *link); its && its->parent == parent)
            add_ratios(held, *link, *its, all);
    return all;
}

void take_hold(const Model &model, MotionLink &link) {
    const auto its = joined(model, link);
    if (!its)
        return;
    const auto driven = find_mate(model, link.driven);
    link.opposed.clear();
    for (const auto &id : link.drivers)
        link.opposed.push_back(opposed(model, link.kind, *find_mate(model, id), *driven, its->turns));
    if (const auto by_belt = belt_opposed(model, link))
        link.opposed.front() = *by_belt;
    hold_offsets(model, link, *its);
}

void take_hold_of(Model &model, std::string_view mate) {
    change_links(model, [&](MotionLink &link) {
        if (link.driven != mate && std::ranges::find(link.drivers, mate) == link.drivers.end())
            return false;
        take_hold(model, link);
        return true;
    });
}

void hold_where_they_stand(Model &model, const std::string &parent) {
    change_links(model, [&](MotionLink &link) {
        const auto its = joined(model, link);
        if (!its || its->parent != parent)
            return false;
        const auto was = link.offsets;
        hold_offsets(model, link, *its);
        return !std::ranges::equal(was, link.offsets, [](double a, double b) { return std::abs(a - b) <= HELD; });
    });
}

bool take_stated(const Model &model, MotionLink &link) {
    Stated stated(model);
    return take(stated, link);
}
bool take_stated(const Model &model, MotorDrive &drive) {
    Stated stated(model);
    return take(stated, drive);
}
std::vector<LinkSize> stated(const Model &model, const MotionLink &link) {
    Stated stated(model);
    std::vector<LinkSize> all;
    for (std::size_t i = 0; i < LINK_SIZES; ++i)
        if (stated.size(link, static_cast<LinkSize>(i)))
            all.push_back(static_cast<LinkSize>(i));
    return all;
}
std::optional<double> stated_by(const Model &model, const core::Part &part, std::string_view name) {
    const auto values = values_of(model, part);
    const auto found = values.find(name);
    return found == values.end() ? std::nullopt : std::optional(found->second);
}
std::optional<double> stated_speed(const Model &model, const std::string &mate) { return Stated(model).at(mate, "speed"); }

std::optional<Clash> against(const Model &model, const MotionLink &link) {
    if (link.drivers.empty())
        return Clash{"Pick the joint that drives."};
    for (const auto &id : link.drivers)
        if (id == link.driven && !(link.kind == LinkKind::screw && link.drivers.size() == 1))
            return Clash{"A joint cannot drive itself. Pick two joints.", {id}};
    auto others = model;
    std::erase_if(others.links, [&](const auto &one) { return one->id == link.id; });
    const auto its = joined(others, link);
    if (!its) {
        for (const auto &id : link.drivers)
            if (find_mate(model, id)->parent != find_mate(model, link.driven)->parent)
                return Clash{"These joints are not in the same sub-assembly, so they cannot be linked."};
        const char *needs = link.kind == LinkKind::gears  ? "A gear pair joins two joints that turn."
                            : link.kind == LinkKind::belt ? "A belt drive goes from a joint that turns to a Slider or a Revolute joint."
                            : link.kind == LinkKind::rack ? "A rack and pinion goes from a joint that turns to a Slider joint."
                                                          : "A lead screw goes from a joint that turns to a Slider joint, or is one Cylindrical joint.";
        return Clash{needs};
    }
    for (const auto &one : others.links)
        if (const auto theirs = joined(others, *one); theirs && one->driven == link.driven && theirs->driven == its->driven)
            return Clash{"This joint is already driven by " + one->name + ".", {link.driven}};
    auto there = held(others, its->parent);
    std::vector<solver::Ratio> added;
    add_ratios(there, link, *its, added);
    for (const auto &ratio : added) {
        const auto all = solver::carried_by(there.assembly, ratio.driver);
        const auto found = std::ranges::find(all, ratio.driven, &solver::Carried::way);
        if (found != all.end() && std::abs(found->per - ratio.per) > SAME_RATIO * std::abs(ratio.per)) {
            // The first link without which the two would not go together is named.
            std::string name;
            for (const auto &one : others.links) {
                auto fewer = others;
                std::erase(fewer.links, one);
                const auto left = solver::carried_by(held(fewer, its->parent).assembly, ratio.driver);
                if (std::ranges::find(left, ratio.driven, &solver::Carried::way) == left.end()) {
                    name = one->name;
                    break;
                }
            }
            return Clash{name.empty() ? "These joints go together already, with another ratio, so this link was not made."
                                      : "These joints go together already, with another ratio, by " + name + ", so this link was not made.",
                         {link.driven}};
        }
        there.assembly.ratios.push_back(ratio);
    }
    others.links.push_back(std::make_shared<const MotionLink>(link));
    const auto all = together(others, link.driven);
    const MotorDrive *first = nullptr;
    for (const auto &drive : others.drives) {
        if (std::ranges::find(all, drive->mate) == all.end())
            continue;
        if (first)
            return Clash{"Two motors would drive these joints: at " + words(model, *find_mate(model, first->mate)) + " and at " +
                             words(model, *find_mate(model, drive->mate)) + ". Delete one of the drives first.",
                         {first->mate, drive->mate}};
        first = drive.get();
    }
    return std::nullopt;
}

std::shared_ptr<const MotorDrive> driven_by(const Model &model, const std::string &mate) {
    const auto all = together(model, mate);
    const auto found = std::ranges::find_if(model.drives, [&](const auto &drive) { return std::ranges::find(all, drive->mate) != all.end(); });
    return found == model.drives.end() ? nullptr : *found;
}

std::string free_name(const Model &model, const std::string &wanted) {
    const auto taken = [&](const std::string &name) { return std::ranges::any_of(model.links, [&](const auto &one) { return one->name == name; }); };
    auto name = wanted;
    for (int number = 2; taken(name); ++number)
        name = wanted + " " + std::to_string(number);
    return name;
}

void settle_links(const Model &before, Model &after) {
    if (after.links.empty() && after.drives.empty())
        return;
    if (before.links == after.links && before.drives == after.drives && before.mates == after.mates && before.parts == after.parts &&
        before.parameters == after.parameters && before.library == after.library && before.instances == after.instances)
        return;
    std::set<std::string_view> mates;
    for (const auto &mate : after.mates)
        mates.insert(mate->id);
    std::erase_if(after.drives, [&](const auto &drive) { return !mates.contains(drive->mate); });
    std::erase_if(after.links, [&](const auto &link) {
        return !mates.contains(link->driven) && std::ranges::none_of(link->drivers, [&](const auto &id) { return mates.contains(id); });
    });
    Stated stated(after);
    change_links(after, [&](MotionLink &link) {
        const bool swept = sweep_belt(after, link);
        if (!take(stated, link))
            return swept;
        if (const auto its = joined(after, link))
            hold_offsets(after, link, *its);
        return true;
    });
    for (auto &drive : after.drives) {
        auto changed = *drive;
        if (take(stated, changed))
            drive = std::make_shared<const MotorDrive>(std::move(changed));
    }
}

void copy_links(Model &model, const std::map<std::string, std::string> &became, const std::map<std::string, std::string> &instances) {
    const auto links = model.links;
    for (const auto &link : links) {
        auto copy = *link;
        bool all = true;
        const auto rename = [&](std::string &id) {
            const auto found = became.find(id);
            all = all && found != became.end();
            if (found != became.end())
                id = found->second;
        };
        std::ranges::for_each(copy.drivers, rename);
        rename(copy.driven);
        if (!all)
            continue;
        if (copy.belt) {
            const auto now = [&](std::string &id) {
                if (const auto found = instances.find(id); found != instances.end())
                    id = found->second;
            };
            std::ranges::for_each(copy.belt->wheels, now);
            now(copy.belt->clamp);
        }
        copy.id = "link-" + core::command_support::next_number(model, "link");
        copy.name = free_name(model, std::string(said(copy.kind)));
        model.links.push_back(std::make_shared<const MotionLink>(std::move(copy)));
    }
    const auto drives = model.drives;
    for (const auto &drive : drives)
        if (const auto found = became.find(drive->mate); found != became.end()) {
            auto copy = *drive;
            copy.id = "drive-" + core::command_support::next_number(model, "drive");
            copy.mate = found->second;
            model.drives.push_back(std::make_shared<const MotorDrive>(std::move(copy)));
        }
}

} // namespace assembly
