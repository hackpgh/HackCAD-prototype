#include "selection.h"

#include <algorithm>
#include <iterator>
#include <utility>
#include <vector>

bool Selection::contains(const render::Item &item) const {
    return std::find(m_items.begin(), m_items.end(), item) != m_items.end();
}

void Selection::set(std::vector<render::Item> items) {
    if (items == m_items)
        return;
    m_items = std::move(items);
    emit changed();
}

void Selection::toggle(const std::vector<render::Item> &items) {
    auto now = m_items;
    const bool all = std::all_of(items.begin(), items.end(), [this](const render::Item &item) { return contains(item); });
    if (all)
        std::erase_if(now, [&](const render::Item &item) { return std::find(items.begin(), items.end(), item) != items.end(); });
    else
        std::copy_if(items.begin(), items.end(), std::back_inserter(now), [this](const render::Item &item) { return !contains(item); });
    set(std::move(now));
}
