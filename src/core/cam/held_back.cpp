#include "core/cam/held_back.h"

#include <algorithm>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

struct Held {
    std::mutex lock;
    std::map<std::pair<std::string, std::string>, Machine> machines; ///< By the folder of the member and the ID.
};

Held &held() {
    static Held one;
    return one;
}

} // namespace

// trace: R-CAM-030.C14
void hold_back(const std::string &member_folder, const Machine &machine) {
    const std::scoped_lock lock(held().lock);
    held().machines.insert_or_assign({member_folder, machine.id}, machine);
}

void release(const std::string &member_folder, const std::string &id) {
    const std::scoped_lock lock(held().lock);
    held().machines.erase({member_folder, id});
}

void apply_held_back(const std::string &member_folder, std::vector<Machine> &machines) {
    const std::scoped_lock lock(held().lock);
    for (const auto &[whose, machine] : held().machines) {
        if (whose.first != member_folder)
            continue;
        const auto there = std::ranges::find(machines, machine.id, &Machine::id);
        if (there == machines.end())
            machines.push_back(machine);
        else
            *there = machine;
    }
}

} // namespace core::cam
