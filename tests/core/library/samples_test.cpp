// Sample projects (R-LIB-011): published as a full copy without what the member leaves out, the space's approval rule, a title
// that is another member's, returned requests, and a space that is not there.
#include "../command_work.h"
#include "../commands.h"
#include "../import_work.h"
#include "../step_text.h"
#include "../temporary.h"

#include "core/files.h"
#include "core/library/samples.h"
#include "core/library/space.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <string>
#include <variant>
#include <vector>

#ifndef _WIN32
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

using namespace std::chrono_literals;

namespace {

// A project with an imported STEP file, a pin map, plates and 40 steps that undo could take back.
commands::Work project() {
    commands::Work work;
    work.good(commands::part("Lamp"));
    for (int i = 0; i < 40; ++i)
        work.good(commands::extrude("part-1", 10 + i, 10, 10));
    work.good(imports::command("holder.step", step_text::written({step_text::alone(step_text::made(kernel::box(10, 10, 10)))}), "part"));
    work.good(commands::make("add_layout", R"({"type":"breadboard-half"})"));
    work.good(commands::make("set_plates", R"({"packing":{"fingerprint":"f","plates":[],"leftOff":[]}})"));
    return work;
}

std::vector<std::string> titles(const library::SampleShelf &shelf, const std::string &origin) {
    std::vector<std::string> result;
    for (const auto &one : shelf.samples)
        if (one.origin == origin)
            result.push_back(one.title + (one.state == "shown" ? "" : " (" + one.state + ")"));
    return result;
}

library::SamplePublishing to(const std::string &folder, bool space, const std::string &who, const std::string &title) {
    return {.folder = folder, .space = space, .who = who, .date = "2026-12-23", .title = title, .description = "A lamp.", .type = {},
            .picture = {}, .plates = true, .pin_map = true};
}

} // namespace

// TC-1: the sample has the shapes of the linked file, the plates and the parts, not the pin map that was left out, no undo and
// no path of the member's.
TEST(samples, a_published_sample_is_a_full_copy_without_what_was_left_out) {
    Temporary folder;
    auto work = project();
    const auto offer = library::offer_of(work.model());
    EXPECT_TRUE(offer.plates);
    EXPECT_TRUE(offer.pin_map);
    ASSERT_EQ(offer.linked, std::vector<std::string>{"holder.step"});
    auto publishing = to(disk::utf8(folder.folder()), false, "Robin", "Desk lamp");
    publishing.pin_map = false;
    const auto done = library::publish_sample(work.model(), publishing);
    ASSERT_TRUE(std::holds_alternative<std::string>(done)) << std::get<core::Refusal>(done).reason;
    EXPECT_EQ(std::get<std::string>(done), "shown");

    const auto file = folder.path("samples/desk-lamp/sample.hackcad");
    const auto opened = core::open(file);
    ASSERT_TRUE(std::holds_alternative<core::Project>(opened));
    const auto &model = std::get<core::Project>(opened).model;
    EXPECT_EQ(model.parts.size(), 2u);
    EXPECT_EQ(model.parts[0]->features.size(), 40u);
    EXPECT_FALSE(model.geometry.empty());
    EXPECT_FALSE(model.netlist);
    EXPECT_TRUE(model.layouts.empty());
    EXPECT_TRUE(model.print && model.print->contains("packing"));
    const auto bytes = bytes_of(file);
    EXPECT_EQ(bytes.find(disk::utf8(folder.folder())), std::string::npos);
    EXPECT_EQ(bytes.find("undo"), std::string::npos);

    const auto shelf = library::read_samples("", disk::utf8(folder.folder()), "Robin", 1s);
    ASSERT_EQ(titles(shelf, "mine"), std::vector<std::string>{"Desk lamp"});
    const auto &mine = shelf.samples.back();
    EXPECT_EQ(mine.includes, (std::vector<std::string>{"linked", "plates"}));
    EXPECT_EQ(mine.owner, "Robin");
    EXPECT_EQ(mine.type, "print3d");
    EXPECT_EQ(titles(shelf, "builtin").size(), 4u);
}

// C3: the space asks for approval; the request is the owner's and the admin's to see, and is approved or returned with a reason.
TEST(samples, the_space_asks_for_approval) {
    Temporary space;
    const auto folder = disk::utf8(space.folder());
    ASSERT_FALSE(library::set_ask_for_approval(folder, true));
    auto work = project();
    ASSERT_EQ(std::get<std::string>(library::publish_sample(work.model(), to(folder, true, "Robin", "Desk lamp"))), "waiting");
    EXPECT_EQ(titles(library::read_samples(folder, "", "Robin", 5s), "space"), std::vector<std::string>{"Desk lamp (waiting)"});
    const auto refused = library::publish_sample(work.model(), to(folder, true, "Kim", "Desk  lamp!"));
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(refused));
    EXPECT_NE(std::get<core::Refusal>(refused).reason.find("Robin"), std::string::npos);

    EXPECT_TRUE(library::return_sample(folder, "desk-lamp", ""));
    EXPECT_FALSE(library::return_sample(folder, "desk-lamp", "Add a picture"));
    const auto returned = library::read_samples(folder, "", "Robin", 5s);
    EXPECT_EQ(titles(returned, "space"), std::vector<std::string>{"Desk lamp (returned)"});
    EXPECT_EQ(returned.samples.back().reason, "Add a picture");

    ASSERT_EQ(std::get<std::string>(library::publish_sample(work.model(), to(folder, true, "Robin", "Desk lamp"))), "waiting");
    EXPECT_FALSE(library::approve_sample(folder, "desk-lamp"));
    EXPECT_TRUE(library::approve_sample(folder, "desk-lamp"));
    const auto shown = library::read_samples(folder, "", "Kim", 5s);
    EXPECT_EQ(shown.state, "reached");
    EXPECT_EQ(titles(shown, "space"), std::vector<std::string>{"Desk lamp"});
    EXPECT_TRUE(shown.faults.empty());
}

// C6: a space folder that is not there gives the built-in samples and the member's, and says the space is offline; a damaged
// sample is named and left out.
TEST(samples, offline_and_damaged) {
    Temporary member;
    const auto shelf = library::read_samples(member.path("not-mounted"), disk::utf8(member.folder()), "Robin", 1s);
    EXPECT_EQ(shelf.state, "offline");
    EXPECT_EQ(titles(shelf, "builtin").size(), 4u);
    std::filesystem::create_directories(member.folder() / "samples" / "broken");
    put(member.path("samples/broken/sample.json"), "{not json");
    const auto damaged = library::read_samples("", disk::utf8(member.folder()), "Robin", 1s);
    EXPECT_TRUE(titles(damaged, "mine").empty());
    ASSERT_EQ(damaged.faults.size(), 1u);
    EXPECT_NE(damaged.faults[0].find("broken"), std::string::npos);
    EXPECT_EQ(library::sample_id("  Desk lamp, v2 "), "desk-lamp-v2");
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(library::publish_sample(project().model(), to(disk::utf8(member.folder()), false, "R", "!!"))));
}

#ifndef _WIN32
// C6: a space that does not answer, as a pipe that nobody writes to, is offline once the patience has passed.
TEST(samples, a_space_that_does_not_answer) {
    Temporary space;
    std::filesystem::create_directories(space.folder() / "samples" / "stuck");
    const auto pipe = space.path("samples/stuck/sample.json");
    ASSERT_EQ(mkfifo(pipe.c_str(), 0600), 0);
    const auto start = std::chrono::steady_clock::now();
    const auto shelf = library::read_samples(disk::utf8(space.folder()), "", "Robin", 200ms);
    EXPECT_LT(std::chrono::steady_clock::now() - start, 5s);
    EXPECT_EQ(shelf.state, "offline");
    EXPECT_EQ(titles(shelf, "builtin").size(), 4u);
    if (const int writer = open(pipe.c_str(), O_WRONLY | O_NONBLOCK); writer >= 0) // lets the thread that waits go
        close(writer);
}
#endif
