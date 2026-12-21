// R-XCH-002 V1 and TC-2: every finished model of the corpus closes in every quality, by a checker that shares no code with the export.
#include "corpus.h"
#include "steps.h"

#include "../core/stl_reader.h"

#include "core/exchange/facets.h"
#include "core/exchange/shapes.h"
#include "core/exchange/stl.h"

#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

TEST(export_of_the_corpus, every_model_is_a_closed_solid) {
    std::size_t files = 0, triangles = 0;
    for (const auto &model : corpus::models()) {
        std::vector<eval::Step> all;
        for (const auto &one : model.make(model.sizes))
            all.push_back(one.step);
        eval::Cache cache;
        const auto body = steps::build(all, cache);
        ASSERT_TRUE(body.solid) << model.name;
        for (const auto &quality : core::exchange::qualities()) {
            SCOPED_TRACE(model.name + ", " + quality.id);
            const auto ready = core::exchange::make_ready({.id = "body", .name = model.name, .solid = body.solid, .problem = {}}, quality);
            EXPECT_EQ(ready.problem, "");
            EXPECT_EQ(ready.checked.open.size(), 0u);
            const auto facts = stl::look_at(stl::read_binary(core::exchange::write_stl({&ready.checked.facets}, {})));
            EXPECT_EQ(facts.open, 0u) << "disconnected edges";
            EXPECT_EQ(facts.flat, 0u) << "degenerate facets";
            EXPECT_GT(facts.volume, 0) << "facing outward";
            ++files;
            triangles += ready.checked.facets.triangles.size();
        }
    }
    EXPECT_EQ(files, 3 * corpus::models().size());
    EXPECT_LT(triangles, 100000u) << "slivers do not make a mesh finer without end";
}
