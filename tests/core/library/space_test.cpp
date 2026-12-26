// The space library on a shared folder (R-LIB-007, R-LIB-008): three origins, a folder that does not answer, safe writes, new
// versions, and parts that wait for an admin's approval.
#include "library_work.h"

#include "../command_work.h"
#include "../commands.h"
#include "../temporary.h"

#include "core/library/insert_commands.h"
#include "core/library/publish.h"
#include "core/library/samples.h"
#include "core/library/space.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <optional>
#include <string>
#include <thread>
#include <variant>
#include <vector>

using namespace library_work;
using namespace std::chrono_literals;

namespace {

namespace fs = std::filesystem;

// A part of a space: the built-in disc magnet with another ID, name and version, and a second size that does not build when
// `broken`.
std::string part_file(const std::string &id, const std::string &version, bool broken = false) {
    return changed(builtin("disc-magnet"), [&](json::Value &file) {
        at(file, "id") = {id};
        at(file, "name") = {std::string("Part ") + id};
        at(file, "version") = {version};
        json::Array sizes{json::Value{json::Object{{"name", {std::string("small")}},
                                                   {"values", {json::Object{{"outside", {std::string("6 mm")}}, {"h", {std::string("2 mm")}}}}}}}};
        sizes.push_back(json::Value{json::Object{
            {"name", {std::string("large")}},
            {"values", {json::Object{{"outside", {std::string(broken ? "-4 mm" : "10 mm")}}, {"h", {std::string(broken ? "0 mm" : "3 mm")}}}}}}});
        at(file, "sizes") = json::Value{std::move(sizes)};
    });
}

// A space folder with its approved folder made.
struct Space {
    Temporary folder;
    Space() { fs::create_directories(folder.folder() / "library"); }
    std::string path() const { return folder.path(""); }
    std::string shelf(const std::string &name) const { return folder.path("library/" + name); }
};

// The parts of a library by origin, as "<id>@<version>".
std::vector<std::string> ids(const library::Library &library, library::Origin origin) {
    std::vector<std::string> found;
    for (const auto &part : library.parts)
        if (part.origin == origin)
            found.push_back(part.id + "@" + part.version);
    return found;
}

library::SpaceLibrary load(const Space &space, const std::string &who, const std::string &cache = {}) {
    return library::load_library(library::Reading{.space = space.path(), .member = {}, .cache = cache, .who = who});
}

bool sees(const library::SpaceLibrary &read, const std::string &id) { return library::find_part(read.library, id) != nullptr; }

const library::Request *request(const library::SpaceLibrary &read, const std::string &id) {
    for (const auto &one : read.space.requests)
        if (one.id == id)
            return &one;
    return nullptr;
}

std::string refusal_of(const std::optional<core::Refusal> &refusal) { return refusal ? refusal->reason : std::string(); }

// Whether permissions keep this process out: not on Windows, nor for the superuser, who may write anywhere.
bool permissions_hold(const Space &space) {
    fs::permissions(space.folder.folder() / "library", fs::perms::owner_read | fs::perms::owner_exec);
    const bool hold = !library::may_approve(space.path());
    fs::permissions(space.folder.folder() / "library", fs::perms::owner_all);
    return hold;
}

} // namespace

// R-LIB-007 TC-1: the built-in, the space's and the member's own parts are listed with their origin; a faulty file is skipped and
// named; the built-in library is never written.
TEST(space_library, three_origins_with_a_faulty_file_skipped) {
    Space space;
    Temporary member;
    put(space.shelf("a.json"), part_file("shop-a", "1"));
    put(space.shelf("b.json"), part_file("shop-b", "1"));
    put(space.shelf("broken.json"), "{ not json");
    fs::create_directories(member.folder() / "library");
    put(member.path("library/mine.json"), part_file("mine", "1"));

    const auto read = library::load_library(library::Reading{.space = space.path(), .member = member.path(""), .cache = {}, .who = "ana"});
    EXPECT_EQ(read.state, "reached");
    EXPECT_EQ(ids(read.library, library::Origin::space), (std::vector<std::string>{"shop-a@1", "shop-b@1"}));
    EXPECT_EQ(ids(read.library, library::Origin::user), (std::vector<std::string>{"mine@1"}));
    EXPECT_FALSE(ids(read.library, library::Origin::builtin).empty());
    ASSERT_EQ(read.library.faulty.size(), 1u);
    EXPECT_EQ(read.library.faulty[0].file, "broken.json");
    EXPECT_FALSE(read.library.faulty[0].reason.empty());

    EXPECT_NE(refusal_of(library::save_part(library::Origin::builtin, space.path(), part_file("x", "1"))), "");
    EXPECT_NE(refusal_of(library::save_part(library::Origin::user, member.path(""), builtin("disc-magnet").text)), "")
        << "a built-in part is never replaced by one of the same ID";
    EXPECT_EQ(refusal_of(library::save_part(library::Origin::user, member.path(""), part_file("mine", "2"))), "");
    EXPECT_EQ(ids(library::load_library(space.path(), member.path("")), library::Origin::user), (std::vector<std::string>{"mine@2"}))
        << "saved over the file that held it";
}

// R-LIB-007 TC-2 (core): a space folder that does not answer keeps nobody waiting longer than the limit; its parts come from the
// local copy of the last reading, marked offline, and the other origins are there.
TEST(space_library, a_folder_that_does_not_answer_gives_the_local_copy) {
    Space space;
    Temporary cache;
    put(space.shelf("a.json"), part_file("shop-a", "1"));
    put(space.shelf("b.json"), part_file("shop-b", "1"));
    const auto copy = cache.path("space-library.json");
    EXPECT_EQ(load(space, "ana", copy).state, "reached");

    const library::ReadSpace hangs = [](const std::string &, const std::string &) -> std::optional<library::SpaceRead> {
        std::this_thread::sleep_for(2s);
        return std::nullopt;
    };
    const auto started = std::chrono::steady_clock::now();
    const auto offline = library::load_library(library::Reading{.space = space.path(), .member = {}, .cache = copy, .who = "ana", .try_space = true, .patience = 200ms}, hangs);
    EXPECT_LT(std::chrono::steady_clock::now() - started, 1500ms);
    EXPECT_EQ(offline.state, "offline");
    EXPECT_EQ(ids(offline.library, library::Origin::space), (std::vector<std::string>{"shop-a@1", "shop-b@1"}));
    EXPECT_FALSE(ids(offline.library, library::Origin::builtin).empty());

    const auto first = library::load_library(library::Reading{.space = space.path(), .member = {}, .cache = copy, .who = "ana", .try_space = false, .patience = 200ms}, hangs);
    EXPECT_EQ(first.state, "waiting") << "a first look shows the copy without waiting for the folder";
    EXPECT_EQ(ids(first.library, library::Origin::space).size(), 2u);

    EXPECT_FALSE(library::read_copy(copy, cache.path("another-space"))) << "the copy of another folder is not used";
    fs::remove_all(space.folder.folder());
    EXPECT_EQ(load(space, "ana", copy).state, "offline") << "a folder that is gone";
}

// R-LIB-007 TC-3: a reader never sees a broken file while a part is written over 100 times; a project keeps version 1 until the
// member accepts version 2, in one step of undo.
TEST(space_library, writes_are_whole_and_a_project_updates_when_asked) {
    Temporary member;
    fs::create_directories(member.folder() / "library");
    put(member.path("library/shop-a.json"), part_file("shop-a", "1"));
    std::atomic<bool> writing = true;
    std::atomic<int> broken = 0, reads = 0;
    std::thread reader([&] {
        while (writing) {
            const auto files = library::read_library_files(member.path(""));
            library::Library library;
            if (files)
                library::add_files(library, *files, library::Origin::user);
            if (!files || !library.faulty.empty() || library.parts.size() != 1)
                ++broken;
            ++reads;
        }
    });
    for (int i = 0; i < 100; ++i)
        EXPECT_EQ(refusal_of(library::save_part(library::Origin::user, member.path(""), part_file("shop-a", i % 2 ? "1" : "2"))), "");
    writing = false;
    reader.join();
    EXPECT_EQ(broken, 0) << "of " << reads << " readings";

    commands::Work work;
    const auto version_1 = part_file("shop-a", "1");
    work.good(commands::make("insert_part", R"({"file":)" + json::write(json::Value{version_1}) + "}"));
    const auto inserted = [&] {
        const auto view = core::library_commands::inserted_parts(work.model());
        return view.member("parts")->as<json::Array>()->front();
    };
    EXPECT_EQ(*inserted().member("version")->as<std::string>(), "1") << "the project keeps its version";
    const auto version_2 = part_file("shop-a", "2");
    work.good(commands::make("update_part", R"({"file":)" + json::write(json::Value{version_2}) + "}"));
    EXPECT_EQ(*inserted().member("version")->as<std::string>(), "2");
    EXPECT_TRUE(work.document.undo());
    EXPECT_EQ(*inserted().member("version")->as<std::string>(), "1") << "one step of undo";
    EXPECT_NE(work.run(commands::make("update_part", R"({"file":)" + json::write(json::Value{part_file("other", "2")}) + "}")), "ok")
        << "a part that the project does not use";
}

// R-LIB-008 TC-1: from request to shelf; only the owner and the admin see a request; returning needs a reason, which reaches the
// owner; who may write to the approved folder is the admin.
TEST(space_library, from_request_to_shelf) {
    Space space;
    if (!permissions_hold(space))
        GTEST_SKIP() << "folder permissions do not keep this process out";
    const auto library = space.folder.folder() / "library";
    ASSERT_EQ(refusal_of(library::set_ask_for_approval(space.path(), true)), "");
    fs::permissions(library, fs::perms::owner_read | fs::perms::owner_exec); // read-only for the members

    const auto sent = library::send_part(space.path(), "ana", part_file("bin", "1"), "2026-12-12");
    ASSERT_TRUE(std::holds_alternative<std::string>(sent)) << std::get<core::Refusal>(sent).reason;
    EXPECT_EQ(std::get<std::string>(sent), "request");
    const auto owner = load(space, "ana");
    EXPECT_FALSE(owner.space.admin);
    ASSERT_NE(request(owner, "bin"), nullptr) << "the owner sees it waiting";
    EXPECT_EQ(request(owner, "bin")->state, "waiting");
    EXPECT_FALSE(sees(owner, "bin")) << "not on the shelf yet";
    const auto second = load(space, "ben");
    EXPECT_EQ(request(second, "bin"), nullptr);
    EXPECT_FALSE(sees(second, "bin"));
    EXPECT_NE(refusal_of(library::approve(space.path(), "bin")), "") << "a member is no admin";

    fs::permissions(library, fs::perms::owner_all); // the admin
    const auto admin = load(space, "admin");
    EXPECT_TRUE(admin.space.admin);
    ASSERT_NE(request(admin, "bin"), nullptr);
    EXPECT_NE(refusal_of(library::return_part(space.path(), "bin", "  ")), "") << "a return needs a reason";
    EXPECT_EQ(refusal_of(library::return_part(space.path(), "bin", "Name the cell size")), "");
    fs::permissions(library, fs::perms::owner_read | fs::perms::owner_exec);
    const auto owner_again = load(space, "ana");
    const auto *returned = request(owner_again, "bin");
    ASSERT_NE(returned, nullptr);
    EXPECT_EQ(returned->state, "returned");
    EXPECT_EQ(returned->reason, "Name the cell size");

    EXPECT_TRUE(std::holds_alternative<std::string>(library::send_part(space.path(), "ana", part_file("bin", "1"), "2026-12-13")));
    const auto sent_again = load(space, "ana");
    ASSERT_NE(request(sent_again, "bin"), nullptr);
    EXPECT_EQ(request(sent_again, "bin")->state, "waiting");
    EXPECT_FALSE(sees(load(space, "ben"), "bin"));
    fs::permissions(library, fs::perms::owner_all);
    EXPECT_EQ(refusal_of(library::approve(space.path(), "bin")), "");
    const auto after = load(space, "ben");
    EXPECT_TRUE(sees(after, "bin")) << "on the shelf for everyone";
    EXPECT_EQ(request(load(space, "ana"), "bin"), nullptr);
}

// R-LIB-008 TC-2: a part that does not build in one size stays a request naming it; a replaced version is kept and brought back.
TEST(space_library, a_broken_part_stays_and_an_earlier_version_comes_back) {
    Space space;
    ASSERT_EQ(refusal_of(library::set_ask_for_approval(space.path(), true)), "");
    ASSERT_TRUE(std::holds_alternative<std::string>(library::send_part(space.path(), "ana", part_file("bin", "1", true), "2026-12-12")));
    const auto refused = refusal_of(library::approve(space.path(), "bin"));
    EXPECT_NE(refused.find("large"), std::string::npos) << refused;
    EXPECT_NE(request(load(space, "admin"), "bin"), nullptr) << "still a request";
    EXPECT_FALSE(sees(load(space, "admin"), "bin"));

    put(space.shelf("knob.json"), part_file("knob", "1"));
    ASSERT_TRUE(std::holds_alternative<std::string>(library::send_part(space.path(), "ben", part_file("knob", "2"), "2026-12-13")));
    const auto review = load(space, "admin");
    const auto *now = library::find_part(review.library, "knob");
    ASSERT_NE(now, nullptr);
    const auto next = std::get<library::Part>(library::read_part(request(review, "knob")->text));
    const auto changed_rows = library::changes(now, next);
    ASSERT_FALSE(changed_rows.empty());
    EXPECT_EQ(*changed_rows.front().member("what")->as<std::string>(), "Version");
    EXPECT_EQ(*changed_rows.front().member("old")->as<std::string>(), "1");

    EXPECT_EQ(refusal_of(library::approve(space.path(), "knob")), "");
    EXPECT_EQ(library::find_part(load(space, "ben").library, "knob")->version, "2");
    EXPECT_EQ(library::earlier_versions(space.path(), "knob"), (std::vector<std::string>{"1"}));
    EXPECT_EQ(refusal_of(library::bring_back(space.path(), "knob", "1")), "");
    EXPECT_EQ(library::find_part(load(space, "ben").library, "knob")->version, "1");
    EXPECT_EQ(library::earlier_versions(space.path(), "knob"), (std::vector<std::string>{"2"})) << "the replaced one is kept too";
}

// R-LIB-008 TC-3 (C6, C9): approval is off until the space turns it on, for parts, templates and samples alike; a stored choice
// stays; a part that waits when approval is switched off stays a request that the admin can approve.
TEST(space_library, approval_is_off_until_the_space_turns_it_on) {
    Space without, asking, switched;
    ASSERT_EQ(refusal_of(library::set_ask_for_approval(asking.path(), true)), "");
    ASSERT_EQ(refusal_of(library::set_ask_for_approval(switched.path(), true)), "");
    ASSERT_EQ(std::get<std::string>(library::send_part(switched.path(), "ana", part_file("early", "1"), "2026-12-12")), "request");
    ASSERT_EQ(refusal_of(library::set_ask_for_approval(switched.path(), false)), "");
    EXPECT_FALSE(load(without, "ben").space.ask_for_approval) << "off in a folder that holds no such setting";
    EXPECT_TRUE(load(asking, "ben").space.ask_for_approval);
    EXPECT_FALSE(load(switched, "ben").space.ask_for_approval);

    commands::Work work;
    work.good(commands::part("Lamp"));
    work.good(commands::extrude("part-1", 10, 10, 10));
    for (const auto *space : {&without, &asking, &switched}) {
        const bool waits = space == &asking;
        SCOPED_TRACE(space == &without ? "no setting" : waits ? "on" : "switched off");
        const auto sent = library::send_part(space->path(), "ana", part_file("bin", "1"), "2026-12-13");
        ASSERT_TRUE(std::holds_alternative<std::string>(sent)) << std::get<core::Refusal>(sent).reason;
        EXPECT_EQ(std::get<std::string>(sent), waits ? "request" : "shelf");
        const auto published = library::publish({.folder = space->path(), .space = true, .who = "ana", .date = "2026-12-13"}, part_file("tray", "1"));
        ASSERT_TRUE(std::holds_alternative<library::Published>(published)) << std::get<core::Refusal>(published).reason;
        EXPECT_EQ(std::get<library::Published>(published).where, waits ? "request" : "shelf");
        const auto sample = library::publish_sample(work.model(), {.folder = space->path(), .space = true, .who = "ana", .date = "2026-12-13",
                                                                   .title = "Desk lamp", .description = "A lamp.", .type = {}, .picture = {},
                                                                   .plates = true, .pin_map = true});
        ASSERT_TRUE(std::holds_alternative<std::string>(sample)) << std::get<core::Refusal>(sample).reason;
        EXPECT_EQ(std::get<std::string>(sample), waits ? "waiting" : "shown");

        const auto second = load(*space, "ben"); // the next reading of another member
        EXPECT_EQ(sees(second, "bin"), !waits);
        EXPECT_EQ(sees(second, "tray"), !waits);
        const auto samples = library::read_samples(space->path(), "", "ben", 5s).samples;
        EXPECT_EQ(std::any_of(samples.begin(), samples.end(), [](const auto &one) { return one.origin == "space" && one.state == "shown"; }), !waits);
    }

    EXPECT_EQ(load(without, "ben").space.requests.size(), 0u);
    const auto later = load(switched, "admin");
    ASSERT_NE(request(later, "early"), nullptr) << "what waited still waits";
    EXPECT_FALSE(sees(later, "early"));
    EXPECT_EQ(refusal_of(library::approve(switched.path(), "early")), "");
    EXPECT_TRUE(sees(load(switched, "ben"), "early"));
}

// What may be sent: IDs that make safe file names, not a built-in one, not over another member's waiting request.
TEST(space_library, refuses_what_may_not_be_sent) {
    Space space;
    ASSERT_EQ(refusal_of(library::set_ask_for_approval(space.path(), true)), "");
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(library::send_part(space.path(), "ana", builtin("disc-magnet").text, "2026-12-12")));
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(library::send_part(space.path(), "ana", part_file("../escape", "1"), "2026-12-12")));
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(library::send_part(space.path(), "ana", "{}", "2026-12-12")));
    ASSERT_TRUE(std::holds_alternative<std::string>(library::send_part(space.path(), "ana", part_file("bin", "1"), "2026-12-12")));
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(library::send_part(space.path(), "ben", part_file("bin", "2"), "2026-12-12")));
    put(space.folder.path("library-requests/stray.request.json"), "{ not json");
    const auto admin = load(space, "admin");
    const auto *stray = request(admin, "stray");
    ASSERT_NE(stray, nullptr) << "a faulty request is listed for the admin with its fault";
    EXPECT_FALSE(stray->fault.empty());
}
