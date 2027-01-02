#include "core/assembly/study_stage.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace assembly {
namespace {

/** A movement that ends nearer to its value than this, in mm or degrees, is there. */
constexpr double THERE = 1e-4;

bool is_moved(const kernel::Motion &from, const kernel::Motion &to) {
    for (std::size_t i = 0; i < from.turn.size(); ++i)
        if (std::abs(from.turn[i] - to.turn[i]) > 1e-9)
            return true;
    return std::abs(from.shift.x - to.shift.x) + std::abs(from.shift.y - to.shift.y) + std::abs(from.shift.z - to.shift.z) > 1e-6;
}

} // namespace

StudyStage::StudyStage(const core::Model &model) : model_(model) {
    for (const auto &parent : jointed(model)) {
        Crew crew{.held = held(model, parent), .bodies = {}, .values = {}};
        const auto settled = solver::settle(crew.held.assembly);
        if (!settled.holds && trouble_.empty()) {
            const auto clash = disagreement(model, parent);
            trouble_ = clash ? clash->reason : "The joints cannot all be held together.";
        }
        crew.bodies = crew.held.assembly.bodies;
        for (const auto &link : crew.held.assembly.links)
            crew.values.push_back(link.values);
        for (std::size_t link = 0; link < crew.held.mates.size(); ++link)
            for (std::size_t freedom = 0; freedom < solver::freedoms(crew.held.assembly.links[link].type).size(); ++freedom)
                ways_.push_back({crews_.size(), {link, freedom}});
        crews_.push_back(std::move(crew));
    }
    // The order of the project, not that of the sub-assemblies.
    std::ranges::stable_sort(ways_, {}, [&](const Way &way) {
        const auto &id = crews_[way.crew].held.mates[way.way.link];
        return std::ranges::find(model.mates, id, [](const auto &mate) { return mate->id; }) - model.mates.begin();
    });
}

std::optional<StudyStage::Way> StudyStage::find(const JointWay &named) const {
    const auto found = std::ranges::find_if(ways_, [&](const Way &way) { return this->named(way) == named; });
    return found == ways_.end() ? std::nullopt : std::optional(*found);
}

JointWay StudyStage::named(const Way &way) const {
    const auto &its = crews_[way.crew].held;
    return {.mate = its.mates[way.way.link], .freedom = std::string(solver::freedoms(its.assembly.links[way.way.link].type)[way.way.freedom])};
}

bool StudyStage::turns(const Way &way) const { return solver::is_turn(named(way).freedom); }

std::string StudyStage::words(const Way &way) const { return way_words(model_, named(way)); }

solver::Range StudyStage::range(const Way &way) const { return crews_[way.crew].held.assembly.links[way.way.link].ranges[way.way.freedom]; }
double StudyStage::value(const Way &way) const { return crews_[way.crew].held.assembly.links[way.way.link].values[way.way.freedom]; }
double StudyStage::at_rest(const Way &way) const { return crews_[way.crew].values[way.way.link][way.way.freedom]; }

std::vector<std::pair<StudyStage::Way, solver::Carried>> StudyStage::with(const Way &way) const {
    std::vector<std::pair<Way, solver::Carried>> all;
    for (const auto &one : solver::carried_by(crews_[way.crew].held.assembly, way.way))
        all.emplace_back(Way{way.crew, one.way}, one);
    return all;
}

std::optional<StudyStage::Missed> StudyStage::bring(const std::vector<Wish> &wishes) {
    std::optional<Missed> missed;
    for (std::size_t i = 0; i < crews_.size(); ++i) {
        std::vector<solver::Drive> drives;
        for (const auto &wish : wishes)
            if (wish.way.crew == i)
                drives.push_back({.link = wish.way.way.link, .freedom = wish.way.way.freedom, .value = wish.value});
        if (drives.empty())
            continue;
        auto &its = crews_[i].held;
        const auto solved = solver::drive(its.assembly, drives);
        if (solved.holds) {
            its.assembly.bodies = solved.bodies;
            for (std::size_t link = 0; link < its.assembly.links.size(); ++link)
                its.assembly.links[link].values = solved.values[link];
        }
        for (const auto &wish : wishes)
            if (wish.way.crew == i && !missed && std::abs(value(wish.way) - wish.value) > THERE)
                missed = Missed{wish.way, value(wish.way), stopped_words(model_, its, wish.way.way, solved)};
    }
    return missed;
}

void StudyStage::rest() {
    for (auto &crew : crews_) {
        crew.held.assembly.bodies = crew.bodies;
        for (std::size_t link = 0; link < crew.values.size(); ++link)
            crew.held.assembly.links[link].values = crew.values[link];
    }
}

void StudyStage::keep() {
    Moment now;
    for (const auto &crew : crews_) {
        now.bodies.push_back(crew.held.assembly.bodies);
        auto &values = now.values.emplace_back();
        for (std::size_t link = 0; link < crew.held.mates.size(); ++link)
            values.push_back(crew.held.assembly.links[link].values);
    }
    kept_.push_back(std::move(now));
}

std::size_t StudyStage::bodies() const {
    std::size_t all = 0;
    for (const auto &crew : crews_)
        all += crew.bodies.size();
    return all;
}

std::pair<std::vector<std::string>, std::vector<std::vector<kernel::Motion>>> StudyStage::places() const {
    std::pair<std::vector<std::string>, std::vector<std::vector<kernel::Motion>>> all;
    all.second.resize(kept_.size());
    for (std::size_t i = 0; i < crews_.size(); ++i)
        for (std::size_t body = 0; body < crews_[i].bodies.size(); ++body) {
            const auto &id = crews_[i].held.bodies[body];
            if (id.empty() || std::ranges::none_of(kept_, [&](const Moment &moment) { return is_moved(crews_[i].bodies[body], moment.bodies[i][body]); }))
                continue;
            all.first.push_back(id);
            for (std::size_t k = 0; k < kept_.size(); ++k)
                all.second[k].push_back(kept_[k].bodies[i][body]);
        }
    return all;
}

std::vector<double> StudyStage::values(const Way &way) const {
    std::vector<double> all;
    all.reserve(kept_.size());
    for (const auto &moment : kept_)
        all.push_back(moment.values[way.crew][way.way.link][way.way.freedom]);
    return all;
}

} // namespace assembly
