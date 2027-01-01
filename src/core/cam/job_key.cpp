#include "core/cam/job_key.h"

#include "core/cam/places_json.h"
#include "core/eval/key.h"
#include "core/eval/plan.h"
#include "core/json.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace core::cam {

std::vector<Remaining> blanks_of(const Model &model, const Job &job, const Placed &placed, const Stop &stop) {
    std::vector<Remaining> left;
    for (const auto &setup : job.setups)
        if (placed.problem.empty())
            left.push_back(remaining(model, job, *placed.blank, setup, stop));
    return left;
}

std::string key_of(Job job, const Placed &placed, const std::vector<Remaining> &left, const Machine *machine, const Material &material) {
    job.name.clear();
    job.material = material.id;
    for (auto &tool : job.tools) {
        tool.number = 0;
        if (tool.bit) {
            tool.bit->name.clear();
            tool.bit->drawer.clear();
            tool.bit->unknown.clear();
        }
    }
    std::ranges::sort(job.tools, {}, &Tool::id);
    for (auto &setup : job.setups) {
        setup.name.clear();
        setup.holding.confirmed.clear();
        for (auto &operation : setup.operations)
            operation.name.clear();
    }
    eval::Hasher hash;
    hash.add(json::write(to_json(job))).add(placed.part_key);
    if (placed.blank)
        hash.add(json::write(box_json(*placed.blank)));
    // Only a job that counts on a thinner blank gets another key by it; what was made of the others before stays good.
    for (const auto &one : left)
        if (!one.taken.empty() || one.doubt)
            hash.add(json::write(box_json(one.blank)));
    if (machine) {
        auto used = *machine; // what only its setup and its sharing need does not outdate a simulation
        used.air_cut.clear();
        used.air_cut_of.clear();
        used.air_cut_test.clear();
        used.shared_as.clear();
        used.version = 0;
        used.history.clear();
        used.circuit_boards = false;
        used.jumper_hole.reset(); // the board has the pads
        used.jumper_pad.reset();
        hash.add(json::write(to_json(used)));
    } else {
        hash.add(std::string());
    }
    return eval::text_of(hash.key());
}

std::string post_key_of(const Job &job, const std::string &key) {
    eval::Hasher hash;
    hash.add(key);
    for (const auto &tool : job.tools)
        hash.add(std::to_string(tool.number)).add(tool.id).add(tool.bit ? tool.bit->name : std::string());
    return eval::text_of(hash.key());
}

// trace: R-CAM-027.C9
std::string trial_key_of(const Machine &machine) {
    const auto all = to_json(machine);
    eval::Hasher hash;
    // All but what no file shows: names, where values are from, what the profile still lacks, and what only the time is worked out with.
    constexpr std::array<std::string_view, 19> BESIDE{"circuitBoards", "jumperHole", "jumperPad", "name", "origins", "owner", "file", "ready", "blocking", "short", "airCut", "airCutOf", "airCutTest", "sharedAs", "spaceFailure", "spaceFailureVersion", "version", "history", "acceleration"};
    for (const auto &[name, value] : *all.as<json::Object>())
        if (std::ranges::find(BESIDE, name) == BESIDE.end())
            hash.add(name).add(json::write(value));
    return eval::text_of(hash.key());
}

std::string key_of(const Model &model, const Job &job, const Machine *machine, const Stop &stop) {
    const auto placed = place(model, job.body, job.blank);
    return key_of(job, placed, blanks_of(model, job, placed, stop), machine, material_of(model, eval::plan_of(model), job));
}

// trace: R-CAM-020.C11
std::string fingerprint_of(const std::string &key, const Program &program) {
    eval::Hasher hash;
    hash.add(key);
    std::string moves;
    for (const auto &setup : program.setups) {
        moves += setup.id + ':';
        for (const auto &operation : setup.operations) {
            moves += operation.id + '=';
            for (const auto &path : operation.path.paths)
                for (const auto &move : path->moves) {
                    moves += std::to_string(static_cast<int>(move.motion)) + ' ';
                    for (const double number : {move.to.x, move.to.y, move.z, move.sweep, move.centre.x, move.centre.y})
                        moves += std::to_string(number) + ' ';
                }
        }
    }
    return eval::text_of(hash.add(moves).key());
}

} // namespace core::cam
