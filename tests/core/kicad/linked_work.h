// A project with a board from KiCad, for the tests of what becomes of it.
#pragma once

#include "core/electronics/linked.h"
#include "core/kicad/kicad_board.h"
#include "core/kicad/linked_text.h"
#include "core/mate_work.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace linked_work {

using core::electronics::Linked;

/** How many of a kind changed in a way. */
inline std::size_t changed(const Linked &link, std::string_view what, std::string_view how) {
    return std::size_t(std::ranges::count_if(link.changes, [&](const auto &one) { return one.what == what && one.how == how; }));
}

struct Arcade : mate_work::Bench {
    explicit Arcade(const std::string &file = kicad(kicad_board::pocket_arcade())) { act("link_board", R"({"file":)" + file + "}"); }

    void reload(const std::string &file) { act("reload_board", R"({"layout":"layout-1","file":)" + file + "}"); }
    std::string again(const std::string &file) { return refused("reload_board", R"({"layout":"layout-1","file":)" + file + "}"); }
    Linked link(std::size_t layout = 0) const { return *model().layouts.at(layout)->board.link; }
    core::electronics::LinkedPart part(const std::string &name) const {
        for (const auto &one : link().parts)
            if (one.name == name)
                return one;
        throw std::runtime_error("no part " + name);
    }
    core::electronics::LinkedHole hole(const std::string &name) const {
        for (const auto &one : link().holes)
            if (one.name == name)
                return one;
        throw std::runtime_error("no hole " + name);
    }
};

} // namespace linked_work
