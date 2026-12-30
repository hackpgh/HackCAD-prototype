// Shapes kept as text in a project (R-FEAT-019 C5, R-XCH-006 C4), when the file is damaged or made to do harm: the step
// that needs one says so, and HackCAD goes on (A-KERN-1 K2, #306). What could crash runs in crash_child.
#include "core/bodies.h"
#include "core/eval/key.h"
#include "core/features/pattern_commands.h"
#include "core/files.h"
#include "core/kernel/history.h"
#include "core/kernel/motion.h"
#include "core/kernel/step.h"
#include "core/kernel/thread.h"
#include "core/model.h"
#include "core/commands.h"

#include <chrono>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "damage.h"
#include "import_work.h"
#include "pattern_work.h"
#include "process.h"
#include "solids.h"
#include "step_text.h"
#include "temporary.h"

namespace {

using namespace kernel;
using pattern_work::Work;
using step_text::made;

Shape made(const Result<Made> &result) {
    if (!result)
        throw std::runtime_error(result.failure().reason);
    return result->shape;
}

Shape plate() {
    const Profile outline{solids::rectangle(0, 0, 40, 30), {{Circle{{12, 15}, 5}}, {Circle{{28, 15}, 3}}}, {}};
    return made(round_edges(made(extrude(outline, {0, 0, 1}, 5)), {1, 3}, 2));
}
Shape vase() {
    const Profile square{solids::rectangle(-10, -10, 10, 10), {}, {}};
    return made(loft_traced({square, {{Circle{{0, 0}, 8}}, {}, {{0, 0, 30}, {1, 0, 0}, {0, 0, 1}}}}));
}
Shape ring() {
    return made(revolve_traced({{Circle{{20, 0}, 4}}, {}, {{}, {1, 0, 0}, {0, -1, 0}}}, {{}, {0, 0, 1}}, 270));
}
Shape groove() {
    return made(thread_cutter({.origin = {}, .axis = {0, 0, 1}, .major = 8, .pitch = 2, .length = 5, .inside = true, .clear = 0, .left = false}));
}
Shape both() { return made(gathered({plate(), made(placed(ring(), mirrored({50, 0, 0}, {1, 0, 0})))})); }

std::string text_of(const Shape &shape) {
    const auto text = shape_text(shape);
    if (!text)
        throw std::runtime_error(text.failure().reason);
    return *text;
}

const std::vector<std::pair<std::string, std::function<Shape()>>> SHAPES{
    {"plate", plate}, {"vase", vase}, {"ring", ring}, {"groove", groove}, {"both", both}};

struct Ended {
    std::string how; ///< `well`, `crashed` or `went on too long`.
    std::vector<std::string> lines;
};

/** Runs crash_child, which writes a report. */
Ended child(const Temporary &folder, std::vector<std::string> arguments) {
    const auto report = folder.path("report");
    arguments.insert(arguments.begin() + 1, report);
    Process process(HACKCAD_CRASH_CHILD, arguments);
    const auto code = process.ended(std::chrono::minutes(4));
    Ended result{!code ? "went on too long" : *code == 0 ? "well" : "crashed", {}};
    std::istringstream lines(bytes_of(report));
    for (std::string line; std::getline(lines, line);)
        result.lines.push_back(line);
    return result;
}

/** Changes an argument of a step without a command, as somebody who edits the file. */
void set(core::Model &model, const std::string &id, const std::string &argument, const json::Value &value) {
    for (auto &part : model.parts) {
        core::Part changed = *part;
        for (auto &feature : changed.features)
            if (feature->id == id) {
                core::Feature other = *feature;
                other.params[argument] = value;
                feature = std::make_shared<const core::Feature>(std::move(other));
            }
        part = std::make_shared<const core::Part>(std::move(changed));
    }
}

std::string frozen(const core::Model &model) {
    for (const auto &feature : model.parts.at(0)->features)
        if (const auto found = feature->params.find("frozen"); found != feature->params.end())
            return *found->second.as<std::string>();
    throw std::runtime_error("no kept shape");
}

const std::string HOLE = R"({"part":"part-1","face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},)"
                         R"("kind":"simple","size":"custom","diameter":6,"through":true,"positions":[{"x":10,"y":10}]})";

/** A project with a mirror copy that keeps its shape, or a body from a STEP file, after its kept shape was changed. */
std::vector<std::string> opened(const std::function<std::string(std::string)> &change, bool imported) {
    Work work;
    core::Model model;
    if (imported) {
        work.good(imports::command("b.step", step_text::written({step_text::alone(plate())}), "part"));
        model = work.model();
        const auto text = change(*model.geometry.begin()->second);
        const auto hash = eval::text_of(eval::sha256(text)); // as somebody would who wants it to be read
        model.geometry = {{hash, std::make_shared<const std::string>(text)}};
        set(model, "import-1", "data", {hash});
    } else {
        work.good(commands::extrude("part-1", 40, 30, 5));
        work.good(commands::make("add_hole", HOLE));
        work.good(commands::make("add_mirror", R"({"part":"part-1","body":"extrude-1","plane":{"plane":"right","offset":50}})"));
        work.good(commands::make("edit_mirror", R"({"feature":"mirror-1","keepLinked":false})"));
        model = work.model();
        set(model, "mirror-1", "frozen", {change(frozen(model))});
    }
    const Temporary folder;
    const auto path = folder.path("damaged.hackcad");
    put(path, core::pack(model, nullptr));
    auto result = child(folder, {"project", path});
    result.lines.push_back(result.how);
    return result.lines;
}

std::string replaced(std::string text, const std::string &what, const std::string &by) {
    const auto at = text.find(what);
    if (at == std::string::npos)
        throw std::runtime_error("no " + what + " in " + text.substr(0, 2000));
    return text.replace(at, what.size(), by);
}

/** The same words, but for the last digits of a number: the kernel makes a direction one long again when it is read. */
void expect_same(const std::string &text, const std::string &other, const std::string &name) {
    std::istringstream words(text), others(other);
    std::string word, expected;
    while (others >> expected) {
        ASSERT_TRUE(words >> word) << name;
        if (word != expected)
            ASSERT_NEAR(std::stod(word), std::stod(expected), 1e-9 * (1 + std::abs(std::stod(expected)))) << name;
    }
    EXPECT_FALSE(words >> word) << name;
}

/** What is done to a kept shape, by hand. */
const std::vector<std::pair<std::string, std::function<std::string(std::string)>>> CHANGES{
    {"cut off", [](const std::string &text) { return text.substr(0, text.size() / 2); }},
    {"cut off in the tables", [](const std::string &text) { return text.substr(0, text.find("Surfaces") + 12); }},
    {"empty", [](const std::string &) { return std::string(" "); }},
    {"many shapes", [](const std::string &text) { return replaced(text, "TShapes ", "TShapes 9"); }},
    {"two thousand million curves", [](const std::string &text) { return replaced(text, "Curves ", "Curves 2000000000 "); }},
    {"no surfaces", [](const std::string &text) { return replaced(text, "Surfaces ", "Surfaces 0 "); }},
    {"a face on a surface that is not there",
     [](const std::string &text) { return text.substr(0, text.find("\nFa\n")) + "\nFa\n0  1e-07 7777 0\n" + text.substr(text.find('\n', text.find("\nFa\n") + 4) + 1); }},
    {"an edge that goes round a circle without end",
     [](const std::string &text) { return replaced(text, " 6.28318530717959\n", " 2147483647\n"); }},
    {"a corner far from its edges", [](const std::string &text) { return replaced(text, "\nVe\n1e-07\n", "\nVe\n1e-07\n1000 "); }},
    {"a gap as large as the shape", [](const std::string &text) { return replaced(text, "\nVe\n1e-07\n", "\nVe\n1000000\n"); }},
    {"a surface inside itself without end",
     [](const std::string &text) {
         std::string deep;
         for (int i = 0; i < 400000; ++i)
             deep += "10 0 1 0 1\n";
         const auto at = text.find('\n', text.find("Surfaces ")) + 1;
         return text.substr(0, at) + deep + text.substr(at);
     }},
};

} // namespace

// The first step to safety: what HackCAD wrote comes back as it was, so that projects go on opening.
TEST(kept_shape, comes_back_as_it_was) {
    for (const auto &[name, make] : SHAPES) {
        const auto shape = make();
        const auto text = text_of(shape);
        const auto back = shape_from_text(text);
        ASSERT_TRUE(back) << name << ": " << back.failure().reason;
        expect_same(text_of(*back), text, name);
        const auto kept = kept_shape(text);
        ASSERT_TRUE(kept) << name << ": " << kept.failure().reason;
        expect_same(text_of(kept->shape), text, name);
        EXPECT_TRUE(kept->closed) << name;
        const auto before = solids::measured(shape), after = solids::measured(*back);
        EXPECT_NEAR(before.volume, after.volume, 1e-9 * before.volume) << name;
        EXPECT_EQ(before.faces, after.faces) << name;
        EXPECT_EQ(before.edges, after.edges) << name;
    }
}

// R-FEAT-019 C5: a project with a damaged copy opens, the other bodies are there and the copy says what is wrong.
TEST(kept_shape, a_damaged_mirror_copy_says_so) {
    if (!Process::supported())
        GTEST_SKIP() << "no second program on this system";
    EXPECT_EQ(opened([](const std::string &text) { return text; }, false),
              (std::vector<std::string>{"open", "extrude-1: ok", "mirror-1: ok", "well"}));
    for (const auto &[name, change] : CHANGES)
        EXPECT_EQ(opened(change, false),
                  (std::vector<std::string>{"open", "extrude-1: ok", "mirror-1: The kept shape cannot be read.", "well"}))
            << name;
}

// R-XCH-006 C4: the same for a shape from a file, with a checksum that fits what somebody put there.
TEST(kept_shape, a_damaged_import_with_a_right_checksum_says_so) {
    if (!Process::supported())
        GTEST_SKIP() << "no second program on this system";
    EXPECT_EQ(opened([](const std::string &text) { return text; }, true),
              (std::vector<std::string>{"open", "import-1: ok", "well"}));
    for (const auto &[name, change] : CHANGES)
        EXPECT_EQ(opened(change, true),
                  (std::vector<std::string>{"open",
                                            "import-1: The shape that came from b.step is damaged in the project file. Import the file again.",
                                            "well"}))
            << name;
}

// Its faces have their names in a list of their own, which has to fit.
TEST(kept_shape, a_copy_without_the_names_of_its_faces_says_so) {
    Work work;
    work.block(0, 0, 10, 10, "5");
    work.good(commands::make("add_mirror", R"({"part":"part-1","body":"extrude-1","plane":{"plane":"right","offset":50}})"));
    work.good(commands::make("edit_mirror", R"({"feature":"mirror-1","keepLinked":false})"));
    auto model = work.model();
    set(model, "mirror-1", "frozenFaces", {std::string()});
    const auto made = core::solid(model, "mirror-1");
    ASSERT_TRUE(made);
    ASSERT_FALSE(*made);
    EXPECT_EQ(made->failure().reason, "The names of the faces of the kept shape cannot be read.");
    const auto sound = core::solid(work.model(), "mirror-1");
    ASSERT_TRUE(sound);
    EXPECT_TRUE(*sound) << sound->failure().reason;
}

// So has what a copy of a library part keeps of it (R-LIB-015 C5).
TEST(kept_shape, a_copy_of_a_part_whose_places_are_damaged_says_so) {
    Work work;
    work.block(0, 0, 10, 10, "5");
    work.good(commands::make("add_mirror", R"({"part":"part-1","body":"extrude-1","plane":{"plane":"right","offset":50}})"));
    work.good(commands::make("edit_mirror", R"({"feature":"mirror-1","keepLinked":false})"));
    for (const char *kept : {R"({"part":"m3-nut"})", R"({"part":"m3-nut","copies":[]})", R"({"part":"m3-nut","copies":[{"at":[1,2]}]})",
                             R"({"copies":[{"at":[1,0,0,0,1,0,0,0,1,0,0,0]}]})"}) {
        auto model = work.model();
        set(model, "mirror-1", "frozenPart", *json::parse(kept));
        const auto made = core::solid(model, "mirror-1");
        ASSERT_TRUE(made && !*made) << kept;
        EXPECT_EQ(made->failure().reason, "What the project keeps of the mirrored part cannot be read.") << kept;
    }
}

// Whatever is changed: it is read or refused, and what is read can be used.
TEST(kept_shape, no_damage_ends_the_program) {
    if (!Process::supported())
        GTEST_SKIP() << "no second program on this system";
    for (const auto &[name, make] : SHAPES) {
        const Temporary folder;
        put(folder.path("shape"), text_of(make()));
        const auto ended = child(folder, {"damaged", folder.path("shape"), "1", "150"});
        EXPECT_EQ(ended.how, "well") << name << " after " << (ended.lines.empty() ? "nothing" : ended.lines.back());
    }
}

// R-FEAT-019 C8: a shape that cannot be read back is not kept; the reason is given.
TEST(kept_shape, a_shape_that_cannot_be_read_back_is_refused) {
    const eval::Solid solid{.shape = plate()};
    const core::pattern_commands::ShapeReader bad = [](const std::string &) {
        return Result<Shape>(Failure{.error = Error::bad_input, .reason = "unreadable on purpose"});
    };
    const auto refused = core::pattern_commands::keep_shape(solid, bad);
    const auto *refusal = std::get_if<core::Refusal>(&refused);
    ASSERT_NE(refusal, nullptr);
    EXPECT_EQ(refusal->reason, "The mirror's shape cannot be kept: unreadable on purpose");
    EXPECT_NE(refusal->reason.find("cannot be kept"), std::string::npos);
    const auto kept = core::pattern_commands::keep_shape(solid);
    ASSERT_TRUE(std::holds_alternative<core::pattern_commands::KeptShape>(kept));
    EXPECT_EQ(std::get<core::pattern_commands::KeptShape>(kept).text, text_of(solid.shape));
}

// R-FEAT-019 C8: a refusal changes nothing in the project.
TEST(kept_shape, unlinking_what_cannot_be_unlinked_is_refused_without_a_change) {
    Work work;
    work.good(commands::extrude("part-1", 100, 30, 5));
    ++work.extrudes;
    const auto mirror = [&](const std::string &args) {
        work.good(commands::make("add_mirror", args));
    };
    mirror(R"({"part":"part-1","items":"steps","steps":["extrude-1"],"plane":{"plane":"right","offset":50}})");
    const auto steps = work.model().parts.at(0)->features.back()->id;
    const auto unlink = [&](const std::string &id) {
        const auto before = core::write(work.model());
        const auto reason = work.run(commands::make("edit_mirror", R"({"feature":")" + id + R"(","keepLinked":false})"));
        EXPECT_EQ(core::write(work.model()), before) << "no change";
        return reason;
    };
    EXPECT_EQ(unlink(steps), "Only a mirror of a whole body can be unlinked.");

    Work other;
    other.good(commands::extrude("part-1", 40, 30, 5));
    other.good(commands::make("add_mirror", R"({"part":"part-1","body":"extrude-1","plane":{"plane":"right","offset":50}})"));
    auto broken = other.model();
    set(broken, "mirror-1", "body", {std::string("nothing-1")}); // a mirror of a body that is not there
    core::Document document{broken, core::builtin_commands()};
    const auto before = core::write(*document.snapshot());
    const auto done = document.execute(commands::make("edit_mirror", R"({"feature":"mirror-1","keepLinked":false})"));
    const auto *again = std::get_if<core::Refusal>(&done);
    ASSERT_NE(again, nullptr);
    EXPECT_EQ(again->reason.rfind("The mirror has no shape to keep: ", 0), 0u) << again->reason;
    EXPECT_EQ(core::write(*document.snapshot()), before) << "no change";
}
