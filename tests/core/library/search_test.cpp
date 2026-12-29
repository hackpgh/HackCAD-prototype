// Finding library parts (R-LIB-002 C2 to C4).
#include "core/library/search.h"

#include <gtest/gtest.h>

#include <chrono>
#include <string>
#include <vector>

#include "../timing.h"

namespace {

library::Part part(std::string id, std::string name, std::string shelf, std::vector<std::string> tags = {}, std::vector<std::string> sizes = {}) {
    library::Part result;
    result.id = std::move(id);
    result.name = std::move(name);
    result.shelf = std::move(shelf);
    result.tags = std::move(tags);
    for (auto &size : sizes)
        result.sizes.push_back({std::move(size), {}});
    return result;
}

// The IDs of what a search finds.
std::vector<std::string> found(const library::Library &library, const std::string &text, const std::vector<std::string> &shown) {
    std::vector<std::string> ids;
    for (const auto index : library::Search(library).find(text, shown))
        ids.push_back(library.parts[index].id);
    return ids;
}

} // namespace

// C2: capitals, spaces, hyphens and `×` do not count; every word must be found, in the name, a size, a tag or the standard.
TEST(library_search, words_are_found_anywhere) {
    library::Library library;
    library.parts = {part("stepper", "NEMA 17 stepper", "motion", {"motor"}), part("screw", "Socket head cap screw", "hardware", {"bolt"}, {"M3 × 10"}),
                     part("rail", "MGN12 rail", "motion")};
    library.parts[1].standard = "ISO 4762";
    EXPECT_EQ(found(library, "nema17", {}), std::vector<std::string>{"stepper"});
    EXPECT_EQ(found(library, "NEMA 17", {}), std::vector<std::string>{"stepper"});
    EXPECT_EQ(found(library, "17 stepper", {}), std::vector<std::string>{"stepper"});
    EXPECT_EQ(found(library, "m3x10", {}), std::vector<std::string>{"screw"});
    EXPECT_EQ(found(library, "M3 × 10 bolt", {}), std::vector<std::string>{"screw"});
    EXPECT_EQ(found(library, "iso4762", {}), std::vector<std::string>{"screw"});
    EXPECT_EQ(found(library, "socket-head", {}), std::vector<std::string>{"screw"});
    EXPECT_TRUE(found(library, "nema 99", {}).empty());
    EXPECT_EQ(found(library, "", {}).size(), 3u);
}

// C3: the exact name, then names that start with the text, then the rest; in each, the shown shelves first.
TEST(library_search, best_matches_come_first) {
    library::Library library;
    library.parts = {part("a", "Hinge pin", "lumber", {"nut"}), part("b", "Nut plate", "hardware"), part("c", "Nut", "lumber"),
                     part("d", "Wing nut", "hardware"), part("e", "Nut", "hardware")};
    EXPECT_EQ(found(library, "nut", {"hardware"}), (std::vector<std::string>{"e", "c", "b", "d", "a"}));
    EXPECT_EQ(found(library, "nut", {"lumber"}), (std::vector<std::string>{"c", "e", "b", "a", "d"}));
}

// R-LIB-002 TC-3 (C4): 5,000 parts, 100 searches, each within 50 ms.
TEST(library_search, five_thousand_parts_are_searched_quickly) {
    library::Library library;
    const std::vector<std::string> shelves = {"hardware", "motion", "electronics", "lumber"};
    for (int i = 0; i < 5000; ++i) {
        std::vector<std::string> sizes;
        for (int j = 0; j < 20; ++j)
            sizes.push_back("M" + std::to_string(2 + j % 6) + " × " + std::to_string(4 + j));
        library.parts.push_back(part("part-" + std::to_string(i), "Part " + std::to_string(i) + " bracket", shelves[i % 4],
                                     {"tag" + std::to_string(i % 97), "metric"}, std::move(sizes)));
    }
    const library::Search search(library);
    const std::vector<std::string> texts = {"bracket", "part 4999", "m3 x 10", "tag13 metric", "nothing at all"};
    for (int i = 0; i < 100; ++i) {
        const auto &text = texts[static_cast<std::size_t>(i) % texts.size()];
        std::vector<std::size_t> hits;
        const double took = timing::best_within(50, [&] {
            const auto start = std::chrono::steady_clock::now();
            hits = search.find(text, {"motion"});
            return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        });
        EXPECT_LE(took, 50) << text;
        if (i == 1)
            EXPECT_EQ(library.parts[hits.front()].id, "part-4999");
    }
}
