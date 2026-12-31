#include "core/electronics/spoken.h"

#include "core/electronics/modules.h"

#include <algorithm>
#include <cctype>
#include <string>

namespace core::electronics {

std::string Spoken::name(const std::string &designator) const {
    const auto own = plain(designator);
    const auto same = std::ranges::count_if(m_model.netlist->parts, [&](const Part &part) { return plain(part.designator) == own; });
    return own == designator || same < 2 ? own : own + " " + designator;
}

std::string Spoken::relay(const std::string &designator) const {
    const auto count = std::ranges::count_if(m_model.netlist->parts, [this](const Part &part) {
        const auto known = m_book.library(part);
        return known && known->electronic && std::ranges::any_of(known->electronic->facts, [](const library::PinFacts &pin) { return pin.power == "common"; });
    });
    return count < 2 ? "relay" : "relay " + designator;
}

std::string Spoken::plain(const std::string &designator) const {
    const auto *part = part_named(*m_model.netlist, designator);
    const auto known = part ? m_book.library(*part) : nullptr;
    const auto *step = part && !part->body.empty() ? step_named(m_model, part->body) : nullptr;
    std::string name = step && !step->name.empty() ? step->name : known ? known->name : designator;
    if (known && name == known->name && name.size() > 1 && std::islower(static_cast<unsigned char>(name[1])))
        name[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(name[0])));
    return name;
}

} // namespace core::electronics
