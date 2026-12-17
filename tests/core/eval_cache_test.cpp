// Keys and the cache of results (R-HIST-001 C2, C7).
#include "core/eval/evaluator.h"

#include <memory>
#include <set>
#include <string>

#include <gtest/gtest.h>

#include "eval_fixtures.h"

using namespace eval;

TEST(eval_key, is_sha_256) { // the examples of FIPS 180-4, and a text that fills a block to the last byte
    EXPECT_EQ(text_of(sha256("")), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    EXPECT_EQ(text_of(sha256("abc")), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    EXPECT_EQ(text_of(sha256("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq")),
              "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    EXPECT_EQ(text_of(sha256(std::string(64, 'a'))), "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb");
}

TEST(eval_key, tells_pieces_apart) {
    EXPECT_NE(Hasher().add("ab").add("c").key(), Hasher().add("a").add("bc").key());
    EXPECT_NE(Hasher().add(1.0).key(), Hasher().add(std::uint64_t{1}).key());
    EXPECT_EQ(Hasher().add(-0.0).key(), Hasher().add(0.0).key());
    EXPECT_NE(Hasher().add(10.0).key(), Hasher().add(10.000000000000002).key());
}

// R-HIST-001.C2: everything that a result depends on is in its key, and nothing else.
TEST(eval_key, covers_what_a_step_depends_on) {
    const StepType type{1, {}};
    const Key before = sha256("a body"), other = sha256("another");
    const auto step = evals::block_step(1, 10);
    std::set<Key> keys{key_of(step, type, before, {other})};
    const auto add = [&](const char *what, const Key &key) { EXPECT_TRUE(keys.insert(key).second) << what; };

    auto changed = step;
    changed.values["height"] = 10.000000000000002;
    add("a value", key_of(changed, type, before, {other}));
    changed = step;
    changed.references["direction"] = "up";
    add("a reference", key_of(changed, type, before, {other}));
    changed = step;
    changed.type = "boss";
    add("the type", key_of(changed, type, before, {other}));
    changed = step;
    changed.id = "block-2";
    add("the ID, after which faces are named", key_of(changed, type, before, {other}));
    add("the version of the code", key_of(step, {2, {}}, before, {other}));
    add("the shape before it", key_of(step, type, other, {other}));
    add("no shape before it", key_of(step, type, {}, {other}));
    add("the shape of another body", key_of(step, type, before, {before}));
    add("no other body", key_of(step, type, before, {}));

    changed = step;
    changed.name = "Lid";
    EXPECT_EQ(key_of(changed, type, before, {other}), key_of(step, type, before, {other})) << "a name is no part of a shape";
}

TEST(eval_cache, drops_what_was_not_used_for_the_longest_time) {
    const auto mesh = [] {
        kernel::Mesh mesh;
        mesh.points.resize(1000);
        return Kept{{}, std::make_shared<const kernel::Mesh>(std::move(mesh)), {}};
    };
    Cache probe;
    probe.keep(sha256("a"), mesh());
    const auto one = probe.size();
    ASSERT_GE(one, 1000 * sizeof(kernel::MeshPoint));

    Cache cache(3 * one);
    for (const auto *name : {"a", "b", "c"})
        cache.keep(sha256(name), mesh());
    EXPECT_EQ(cache.count(), 3u);
    EXPECT_TRUE(cache.find(sha256("a")).mesh); // used again
    cache.keep(sha256("d"), mesh());
    EXPECT_EQ(cache.count(), 3u);
    EXPECT_LE(cache.size(), cache.limit());
    EXPECT_TRUE(cache.find(sha256("a")).mesh);
    EXPECT_FALSE(cache.find(sha256("b")).mesh);
    cache.keep(sha256("a"), mesh()); // a second time
    EXPECT_EQ(cache.count(), 3u);
    EXPECT_EQ(cache.size(), 3 * one);

    Cache smaller(one / 2);
    smaller.keep(sha256("a"), mesh());
    EXPECT_EQ(smaller.count(), 0u) << "larger than the limit alone";
    EXPECT_EQ(smaller.size(), 0u);
    cache.clear();
    EXPECT_EQ(cache.size(), 0u);
    EXPECT_EQ(Cache().limit(), 512u * 1024 * 1024);
}
