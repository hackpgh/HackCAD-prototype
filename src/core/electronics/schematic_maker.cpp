#include "core/electronics/schematic_maker.h"

#include "core/electronics/placed.h"
#include "core/electronics/schematic_kept.h"
#include "core/library/part.h"

#include <array>
#include <functional>
#include <memory>
#include <mutex>
#include <utility>

namespace core::electronics {
namespace {

using namespace schematic;

/** What the library says of a part. The copy a project keeps may be older than the symbols; then the library of HackCAD has the word. */
std::shared_ptr<const library::Electronic> looks_of(const Model &model, const Part &part) {
    const auto kept = electronic_part(model, part.library);
    if (kept && !kept->electronic->symbol.empty())
        return {kept, &*kept->electronic};
    const auto *built_in = library::find_part(library::builtin_library(), part.library);
    if (built_in && built_in->electronic)
        return {std::shared_ptr<const void>(), &*built_in->electronic}; // it lives as long as the program
    return kept ? std::shared_ptr<const library::Electronic>(kept, &*kept->electronic) : nullptr;
}

LooksOf looks_in(const Model &model) {
    return [&model](const Part &part) { return looks_of(model, part); };
}

/** The last drawing with the kept places, and the last one without. */
struct Remembered {
    std::shared_ptr<const Netlist> netlist;
    decltype(Model::library) library;
    Wish wish;
    std::shared_ptr<const Drawing> drawing;
};

struct Memory {
    std::mutex lock;
    std::array<Remembered, 2> last;
};

Memory &memory() {
    static Memory one;
    return one;
}

} // namespace

Wish wish_of(const Model &model) { return model.schematic ? Wish{.iec = model.schematic->iec, .places = model.schematic->places} : Wish{}; }

std::shared_ptr<const Drawing> schematic_of(const Model &model, bool tidy, const std::function<bool()> &stop) {
    if (!model.netlist)
        return std::make_shared<const Drawing>();
    auto wish = wish_of(model);
    if (tidy)
        wish = {.iec = wish.iec, .places = {}, .tidy = true};
    auto &last = memory().last[tidy ? 1 : 0];
    {
        const std::scoped_lock hold(memory().lock);
        if (last.drawing && last.netlist == model.netlist && last.library == model.library && last.wish == wish)
            return last.drawing;
    }
    auto made = std::make_shared<const Drawing>(draw(*model.netlist, looks_in(model), wish, stop));
    if (stop && stop())
        return made;
    const std::scoped_lock hold(memory().lock);
    last = {.netlist = model.netlist, .library = model.library, .wish = std::move(wish), .drawing = made};
    return made;
}

Drawing symbols_of(const Model &model, Wish wish) {
    wish.lines = false;
    return model.netlist ? draw(*model.netlist, looks_in(model), wish) : Drawing{};
}

} // namespace core::electronics
