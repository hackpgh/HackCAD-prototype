#include "core/electronics/linked_gone.h"

#include "core/electronics/board_features.h"
#include "core/electronics/layout.h"
#include "core/electronics/linked.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace core::electronics {
namespace {

/** The step that is the solid of a layout; empty when it has none. */
std::string board_of(const Model &model, const std::string &layout) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (belongs(*feature, "board", layout))
                return feature->id;
    return {};
}

/** Whether a text has a name that no digit follows, so that `hole-1` is not found in `hole-12`. */
bool has(std::string_view text, const std::string &name) {
    for (auto at = text.find(name); at != std::string_view::npos; at = text.find(name, at + 1)) {
        const auto end = at + name.size();
        if (end == text.size() || text[end] < '0' || text[end] > '9')
            return true;
    }
    return false;
}

} // namespace

GoneItems::GoneItems(const Model &model) {
    for (const auto &layout : model.layouts) {
        const auto &link = layout->board.link;
        if (!link || link->gone.empty())
            continue;
        const auto board = board_of(model, layout->id);
        for (const auto &one : link->gone)
            items_.insert_or_assign(one.what == "hole" ? board + "/" + one.id : one.id, Item{one.name, link->file});
    }
}

std::string GoneItems::named_in(std::string_view text) const {
    std::string names, file;
    std::size_t count = 0;
    for (const auto &[id, item] : items_)
        if (has(text, id)) {
            names += (count++ == 0 ? "" : ", ") + item.name;
            file = item.file;
        }
    return count == 0 ? std::string() : names + (count == 1 ? " is" : " are") + " no longer in " + file + ".";
}

} // namespace core::electronics
