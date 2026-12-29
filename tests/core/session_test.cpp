// Recovery copies, the journal and getting a project back (R-APP-007, R-APP-008).
#include "core/session.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <random>
#include <string_view>
#include <thread>

#include <gtest/gtest.h>

#include "commands.h"
#include "process.h"
#include "random_work.h"
#include "temporary.h"
#include "timing.h"

namespace {

using core::Session;

constexpr std::int64_t SECOND = 1000;

// A recovery folder and a clock that a test sets.
struct Desk {
    Temporary files, recovery;
    std::int64_t now = 1'800'000'000'000;

    core::Recovery settings() {
        core::Recovery result;
        result.folder = recovery.path("HackCAD"); // not there yet
        result.clock = [this] { return now; };
        return result;
    }
    std::vector<core::Recoverable> found() { return core::find_recoverable(recovery.path("HackCAD")); }
    // All files in the recovery folder, with their paths in it.
    std::vector<std::string> kept() const {
        std::vector<std::string> result;
        for (const auto &file : std::filesystem::recursive_directory_iterator(recovery.folder()))
            if (file.is_regular_file())
                result.push_back(disk::utf8(file.path()));
        return result;
    }
    // The one file whose name begins like this; empty when there is none.
    std::string kept(const std::string &name) const {
        for (const auto &file : kept())
            if (disk::utf8(disk::native(file).filename()).starts_with(name))
                return file;
        return "";
    }
    // Saves a project with one part and returns its path.
    std::string project(const std::string &name) {
        Session session;
        EXPECT_TRUE(std::holds_alternative<std::uint64_t>(session.execute(commands::part("Box"))));
        EXPECT_FALSE(session.save(files.path(name)));
        return files.path(name);
    }
    std::unique_ptr<Session> open(const std::string &path) {
        return std::get<std::unique_ptr<Session>>(Session::open(path, {}, settings()));
    }
    Session::Restored restore() {
        const auto list = found();
        if (list.size() != 1)
            throw std::runtime_error(std::to_string(list.size()) + " projects to restore");
        auto result = Session::restore(list[0].id, settings());
        if (const auto *refusal = std::get_if<core::Refusal>(&result))
            throw std::runtime_error(refusal->reason);
        return std::get<Session::Restored>(std::move(result));
    }
};

void run(Session &session, const std::string &command) {
    const auto result = session.execute(command);
    if (const auto *refusal = std::get_if<core::Refusal>(&result))
        FAIL() << command << ": " << refusal->reason;
}

std::string text(const Session &session) { return core::write(*session.document().snapshot()); }

std::string replaced_once(std::string content, const std::string &from, const std::string &to) {
    return content.replace(content.find(from), from.size(), to);
}

// What a crash leaves behind: the recovery data as it is now, without the program that holds it.
void crash(Desk &desk, std::unique_ptr<Session> session) {
    session->finish_copy();
    Temporary aside;
    const auto folder = desk.recovery.folder() / "HackCAD";
    std::filesystem::create_directories(aside.folder() / "data");
    for (const auto &place : std::filesystem::directory_iterator(folder)) {
        std::filesystem::create_directories(aside.folder() / "data" / place.path().filename());
        for (const auto &file : std::filesystem::directory_iterator(place))
            if (file.path().filename() != "lock") // which Windows lets nobody read
                std::filesystem::copy(file, aside.folder() / "data" / place.path().filename());
        put(disk::utf8(aside.folder() / "data" / place.path().filename() / "lock"), "");
    }
    session.reset();
    std::filesystem::remove_all(folder);
    std::filesystem::copy(aside.folder() / "data", folder, std::filesystem::copy_options::recursive);
}

// Undoes everything and returns the texts on the way.
std::vector<std::string> undo_all(Session &session) {
    std::vector<std::string> result{text(session)};
    while (session.undo())
        result.push_back(text(session));
    return result;
}

} // namespace

// R-APP-007 TC-1
TEST(session, copies_come_every_minute_and_only_when_needed) {
    Desk desk;
    const auto path = desk.project("a.hackcad");
    const auto before = zip::crc32(bytes_of(path));
    const auto session = desk.open(path);
    const auto start = desk.now;
    std::vector<std::int64_t> copies;
    std::string last;
    for (std::int64_t second = 0; second <= 300; ++second) {
        desk.now = start + second * SECOND;
        if (second == 0)
            run(*session, commands::part("New"));
        if (second == 70)
            run(*session, commands::part("Newer"));
        session->tick();
        session->finish_copy();
        if (const auto copy = desk.kept("copy-"); copy != last) {
            copies.push_back(second);
            last = copy;
            EXPECT_EQ(session->state().copied, desk.now);
        }
    }
    EXPECT_EQ(copies, (std::vector<std::int64_t>{60, 130}));
    EXPECT_EQ(desk.files.names().size(), 1u);
    EXPECT_EQ(zip::crc32(bytes_of(path)), before);
    EXPECT_EQ(desk.kept().size(), 4u) << "lock, journal, the newest copy and the spare that the next copy goes over";
    const auto copy = core::open(last);
    EXPECT_EQ(std::get<core::Project>(copy).model.parts.size(), 3u);

    while (session->undo()) {
    }
    EXPECT_FALSE(session->state().unsaved);
    desk.now += 100 * SECOND;
    session->tick();
    session->finish_copy();
    EXPECT_EQ(desk.kept("copy-"), last) << "nothing is unsaved";
}

TEST(session, a_clock_that_is_set_back_does_not_stop_the_copies) {
    Desk desk;
    const auto session = desk.open(desk.project("a.hackcad"));
    run(*session, commands::part("New"));
    desk.now -= 3600 * SECOND;
    session->tick();
    desk.now += 60 * SECOND;
    session->tick();
    session->finish_copy();
    EXPECT_NE(desk.kept("copy-"), "");
}

// R-APP-007 TC-2. A copy is written over the space of the copy before the last one, which is kept as a spare instead of
// being deleted: after a large file is deleted, the system can hold up the journal line of a change for 25 to 40 ms
// (#218). The newest copy stays as it is until the next one is complete, so that a crash can always use one.
TEST(session, a_copy_goes_over_the_space_of_the_one_before) {
    Desk desk;
    const auto path = desk.project("a.hackcad");
    auto session = desk.open(path);
    const auto copy = [&](const std::string &part) {
        run(*session, commands::part(part));
        desk.now += 60 * SECOND;
        session->tick();
        session->finish_copy();
        return bytes_of(desk.kept("copy-"));
    };
    // A second name for the spare's file, to see what is written into it.
    const auto link = [&](const std::string &name) {
        std::error_code error;
        std::filesystem::create_hard_link(disk::native(desk.kept("spare")), disk::native(desk.files.path(name)), error);
        if (error)
            std::printf("no hard links here (%s): where the copy goes is not checked\n", error.message().c_str());
        return error ? std::string() : desk.files.path(name);
    };

    const auto first = copy("First");
    EXPECT_EQ(desk.kept("spare"), "") << "nothing to keep yet";
    const auto second = copy("Second, with a longer name");
    ASSERT_NE(desk.kept("spare"), "");
    EXPECT_EQ(bytes_of(desk.kept("spare")), first) << "the copy before is kept as it was";
    EXPECT_EQ(desk.kept().size(), 4u) << "lock, journal, copy and spare";

    const auto was_first = link("was first");
    const auto third = copy("Third");
    EXPECT_EQ(bytes_of(desk.kept("spare")), second);
    EXPECT_EQ(desk.kept().size(), 4u);
    if (!was_first.empty())
        EXPECT_EQ(bytes_of(was_first), third) << "the copy went into a new file";

    // A shorter copy over a longer spare: nothing of the spare is left at its end.
    const auto was_second = link("was second");
    ASSERT_TRUE(session->undo());
    ASSERT_TRUE(session->undo());
    const auto fourth = copy("4");
    ASSERT_LT(fourth.size(), second.size());
    EXPECT_TRUE(std::holds_alternative<core::Project>(core::open(desk.kept("copy-"))));
    if (!was_second.empty())
        EXPECT_EQ(bytes_of(was_second), fourth) << "the copy went into a new file";

    // The copy that went into the spare is the one a crash starts from when the file is gone; the spare is never used.
    const auto expected = text(*session);
    crash(desk, std::move(session));
    std::filesystem::remove(disk::native(path));
    const auto restored = desk.restore();
    EXPECT_EQ(restored.left_out, 0u);
    EXPECT_TRUE(text(*restored.session) == expected);
}

// R-APP-007 TC-2. Computers have hiccups of their own, so the best of some runs counts. The 2,000 features alone are
// written in less time than the limit, so a copy that holds up the window would pass: a large file in the project makes
// it slow. The 5 ms are judged in the builds that members get. In a build with sanitizers or without optimisation and in
// WebAssembly (see timing.h) the longest change has to take less than half of a change that waits for its copy: a copy
// that holds up the window still fails there, the 6 to 13 ms that the sanitizers on Linux add to some runs do not. In
// the simulator the times are only printed. That the copy is whole and no change is lost is checked everywhere. The
// copy's thread shares no lock with the window. On a Mac the system held a journal line for 24 to 61 ms in 1 first run
// in 13 while it freed the 128 MB of the copy before (#218): a copy now goes over the space of the one before, and the
// runs start after a second copy, so that every copy of them does so, as in the app from its third copy on.
TEST(session, autosave_does_not_get_in_the_way) {
    Desk desk;
    core::Project project;
    core::Part part{"part-1", "Box", {}};
    for (int i = 1; i <= 2000; ++i) {
        const auto number = std::to_string(i);
        part.features.push_back(std::make_shared<const core::Feature>(core::Feature{
            "extrude-" + number, "extrude", "Extrude " + number, {{"width", {1.5}}, {"depth", {2.5}}, {"distance", {3.5}}}}));
    }
    project.model.parts.push_back(std::make_shared<const core::Part>(std::move(part)));
    project.model.last_numbers = {{"part", 1}, {"extrude", 2000}};
    std::string noise(128 << 20, '\0'); // does not get smaller when it is packed
    std::mt19937 random(161);
    std::generate(noise.begin(), noise.end(), [&] { return static_cast<char>(random() & 0xff); });
    core::Extras extras;
    extras.entries = {zip::pack("manifest.json", ""), zip::pack("document.json", ""), zip::pack("library/large.bin", noise)};
    project.extras = std::make_shared<const core::Extras>(std::move(extras));
    auto kept = std::make_unique<Session>(std::move(project), "", desk.settings());
    auto &session = *kept;

    using Clock = std::chrono::steady_clock;
    const auto change = [&](int i) {
        const auto command = commands::distance("extrude-" + std::to_string(1 + i % 2000), 4 + i % 7);
        const auto start = Clock::now();
        run(session, command);
        session.tick();
        return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    };
    constexpr double LIMIT = 5;

    // What the fault looks like: a change that waits for its copy.
    change(0);
    desk.now += 61 * SECOND;
    const auto start = Clock::now();
    change(1);
    session.finish_copy();
    const auto waiting = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    ASSERT_EQ(session.state().copied, desk.now);
    std::printf("a change that waits for its copy: %.3f ms\n", waiting);
    // Where the 5 ms say nothing about the app, a change must still not wait for its copy.
    constexpr bool JUDGED = timing::SLOW_BUILD.empty() && !timing::WEBASSEMBLY;
    const double limit = JUDGED ? LIMIT : waiting / 2;
    if (!JUDGED) {
        const auto how = timing::WEBASSEMBLY ? std::string_view("for WebAssembly") : timing::SLOW_BUILD;
        std::printf("built %.*s: held to half of a change that waits, %.3f ms, not to %.0f ms\n",
                    static_cast<int>(how.size()), how.data(), limit, LIMIT);
    }

    // A second copy, so that every copy of the runs goes over the spare, as in the app from its third copy on (#218).
    change(2);
    desk.now += 61 * SECOND;
    session.tick();
    session.finish_copy();
    ASSERT_NE(desk.kept("spare"), "");

    // Work of other programs holds up any change now and then, a copy that is in the way does so in every run. So the best run
    // counts, on its own for the changes while the copy is written, with the one that sees its end, and for those after it: a
    // busy computer seldom leaves the whole of a run alone (#368).
    constexpr int BEFORE = 30, AFTER = 20, MOST = 1000;
    double during = 1e9, after = 1e9;
    int at = 2; // the changes above
    for (int attempt = 1; attempt <= 24 && std::max(during, after) > limit; ++attempt) {
        auto next = Clock::now();
        const auto longest_of = [&](int changes, const auto &more) { // of this many changes, and of all while there are more
            std::vector<double> took;
            while (static_cast<int>(took.size()) < changes || (more() && static_cast<int>(took.size()) < MOST)) {
                took.push_back(change(++at)); // each with a feature of its own
                std::this_thread::sleep_until(next += std::chrono::milliseconds(16));
            }
            std::sort(took.begin(), took.end());
            return std::pair(took[took.size() / 2], took.back());
        };
        const auto none = [] { return false; };
        const double usual = longest_of(BEFORE, none).first;
        desk.now += 61 * SECOND; // so that a copy starts now
        const double first = longest_of(1, none).second;
        const auto copied = session.document().snapshot();
        const double running = std::max(first, longest_of(1, [&] { return session.state().copied != desk.now; }).second) - usual;
        const double later = longest_of(AFTER, none).second - usual;
        during = std::min(during, running);
        after = std::min(after, later);
        std::printf("autosave, run %d: median before %.3f ms, longest during it %.3f ms more, after it %.3f ms more\n", attempt, usual,
                    running, later);
        session.finish_copy();
        ASSERT_EQ(session.state().copied, desk.now);
        EXPECT_EQ(session.state().problem, "");
        const auto copy = core::open(desk.kept("copy-"));
        ASSERT_TRUE(std::holds_alternative<core::Project>(copy));
        EXPECT_TRUE(core::write(std::get<core::Project>(copy).model) == core::write(*copied)) << "the copy is not what was there";
        EXPECT_GT(std::filesystem::file_size(disk::native(desk.kept("copy-"))), noise.size()) << "the large file is not in the copy";
    }
    if constexpr (!timing::SIMULATOR) {
        EXPECT_LE(during, limit) << "milliseconds, while the copy is written";
        EXPECT_LE(after, limit) << "milliseconds, after the copy";
        EXPECT_GE(waiting, 2 * LIMIT) << "milliseconds: the copy is too quick to show that it holds up the window";
    }

    // The changes made while the copy was written are not lost either.
    const auto expected = text(session);
    crash(desk, std::move(kept));
    const auto restored = desk.restore();
    EXPECT_EQ(restored.left_out, 0u);
    EXPECT_TRUE(text(*restored.session) == expected) << "a change is lost";
}

// R-APP-007 TC-3
TEST(session, recovery_data_goes_when_it_is_not_needed) {
    Desk desk;
    const auto first_path = desk.project("a.hackcad"), second_path = desk.project("b.hackcad");
    auto first = desk.open(first_path), second = desk.open(second_path);
    EXPECT_TRUE(desk.kept().empty()) << "nothing before the first change";
    for (const auto *session : {&first, &second})
        for (const auto *part : {"New", "Newer"}) { // two copies, so that the spare is there as well
            run(**session, commands::part(part));
            desk.now += 60 * SECOND;
            (*session)->tick();
            (*session)->finish_copy();
        }
    EXPECT_EQ(desk.kept().size(), 8u);
    ASSERT_FALSE(first->save(first_path));
    EXPECT_FALSE(first->state().copied);
    EXPECT_EQ(desk.kept().size(), 4u);
    second.reset();
    EXPECT_TRUE(desk.kept().empty());
    EXPECT_TRUE(std::filesystem::is_empty(desk.recovery.folder() / "HackCAD"));

    run(*first, commands::part("After saving"));
    EXPECT_EQ(desk.kept().size(), 2u);
}

namespace {

// A disk that refuses while told to, after half of the bytes.
struct Moody : disk::Disk {
    std::atomic<bool> full = false;
    std::error_code write(std::FILE *file, std::string_view bytes) override {
        if (!full)
            return Disk::write(file, bytes);
        Disk::write(file, bytes.substr(0, bytes.size() / 2));
        return std::make_error_code(std::errc::no_space_on_device);
    }
};

} // namespace

// R-APP-007 C5 and R-APP-008 C1 when the disk is full for a while
TEST(session, says_when_it_cannot_write_and_catches_up) {
    Desk desk;
    Moody disk;
    auto settings = desk.settings();
    settings.disk = &disk;
    auto session = std::make_unique<Session>(core::Project(), "", settings);
    run(*session, commands::part("A"));
    EXPECT_EQ(session->state().problem, "");
    disk.full = true;
    run(*session, commands::part("B"));
    run(*session, commands::part("C"));
    EXPECT_EQ(session->state().problem, "the disk is full");
    disk.full = false;
    session->tick();
    EXPECT_EQ(session->state().problem, "");
    run(*session, commands::part("D"));

    disk.full = true;
    desk.now += 60 * SECOND;
    session->tick();
    session->finish_copy();
    EXPECT_EQ(session->state().problem, "the disk is full");
    EXPECT_FALSE(session->state().copied);
    disk.full = false;
    desk.now += 59 * SECOND;
    session->tick();
    session->finish_copy();
    EXPECT_FALSE(session->state().copied);
    desk.now += SECOND;
    session->tick();
    session->finish_copy();
    EXPECT_EQ(session->state().copied, desk.now);
    EXPECT_EQ(session->state().problem, "");

    const auto expected = undo_all(*session);
    while (session->redo()) {
    }
    crash(desk, std::move(session));
    const auto restored = desk.restore();
    EXPECT_EQ(restored.left_out, 0u);
    EXPECT_EQ(undo_all(*restored.session), expected);
    EXPECT_EQ(expected.size(), 5u);
}

TEST(session, a_recovery_folder_that_cannot_be_made_stops_nobody) {
    Desk desk;
    put(desk.recovery.path("HackCAD"), "a file where the folder should be");
    Session session({}, "", desk.settings());
    run(session, commands::part("A"));
    EXPECT_NE(session.state().problem, "");
    EXPECT_TRUE(desk.found().empty());
    std::filesystem::remove(desk.recovery.folder() / "HackCAD");
    run(session, commands::part("B"));
    EXPECT_EQ(session.state().problem, "");
    EXPECT_FALSE(desk.kept("journal").empty());
}

// R-APP-008 C2, for every point in the life of a project
TEST(session, a_crash_at_any_point_gives_the_same_project_and_undo_list) {
    for (unsigned seed = 1; seed <= 30; ++seed) {
        Desk desk;
        auto session = desk.open(desk.project("bracket.hackcad"));
        RandomWork work(seed);
        for (unsigned i = 0; i < 20 + seed; ++i) {
            work.step(*session);
            desk.now += 7 * SECOND;
            session->tick();
            session->finish_copy();
            if (i == seed / 2)
                ASSERT_FALSE(session->save(session->path()));
        }
        const auto expected = text(*session);
        const auto changed = desk.now - 7 * SECOND;
        crash(desk, std::move(session));
        auto restored = desk.restore();
        EXPECT_EQ(text(*restored.session), expected) << seed;
        EXPECT_EQ(restored.left_out, 0u);
        EXPECT_EQ(restored.last_change, changed);
        EXPECT_TRUE(restored.session->state().unsaved);
        EXPECT_EQ(restored.session->path(), desk.files.path("bracket.hackcad"));
        EXPECT_EQ(restored.session->document().events().size(), 1u);

        // It goes on from there, and the next crash loses nothing either.
        for (int i = 0; i < 10; ++i)
            restored.session->undo();
        run(*restored.session, commands::part("After the crash"));
        const auto again = undo_all(*restored.session);
        while (restored.session->redo()) {
        }
        crash(desk, std::move(restored.session));
        EXPECT_EQ(undo_all(*desk.restore().session), again) << seed;
    }
}

// R-TYPE-002 C5, R-APP-009 C6: the type and the units are in the journal and the copies.
TEST(session, the_type_and_units_survive_a_crash) {
    core::Project made;
    made.model.type = "jewelry";
    made.model.based_on = "machining";
    made.model.units = core::Units::inch_decimals;
    for (const bool copied : {false, true}) {
        Desk desk;
        auto session = std::make_unique<Session>(made, "", desk.settings());
        run(*session, commands::part("Ring"));
        if (copied) {
            desk.now += 61 * SECOND;
            session->tick();
        }
        run(*session, commands::make("set_units", R"({"units":"in_fractions"})"));
        crash(desk, std::move(session));
        const auto restored = desk.restore();
        const auto model = restored.session->document().snapshot();
        EXPECT_EQ(model->type, "jewelry");
        EXPECT_EQ(model->based_on, "machining");
        EXPECT_EQ(model->units, core::Units::inch_fractions);
        ASSERT_TRUE(restored.session->undo());
        EXPECT_EQ(restored.session->document().snapshot()->units, core::Units::inch_decimals);
    }
}

// R-TYPE-007 C2: so is a change of the type, and undo still takes it back.
TEST(session, a_change_of_the_type_survives_a_crash) {
    Desk desk;
    auto session = std::make_unique<Session>(core::Project{}, "", desk.settings());
    run(*session, commands::part("Arm"));
    run(*session, commands::make("set_type", R"({"type":"machining","basedOn":"machining","toolSets":["motion","cnc"]})"));
    crash(desk, std::move(session));
    const auto restored = desk.restore();
    const auto model = restored.session->document().snapshot();
    EXPECT_EQ(model->type, "machining");
    EXPECT_EQ(model->based_on, "machining");
    EXPECT_EQ(model->tool_sets, (std::vector<std::string>{"motion", "cnc"}));
    ASSERT_TRUE(restored.session->undo());
    EXPECT_EQ(restored.session->document().snapshot()->type, "print3d");
    EXPECT_TRUE(restored.session->document().snapshot()->tool_sets.empty());
}

// Undo reaches changes from before the file or the copy that a project is rebuilt from.
TEST(session, undo_across_a_save_survives_a_crash) {
    for (const bool file_changed : {false, true}) {
        Desk desk;
        auto session = desk.open(desk.project("a.hackcad"));
        run(*session, commands::extrude("part-1", 1, 1, 1));
        run(*session, commands::distance("extrude-1", 2, "drag"));
        ASSERT_FALSE(session->save(session->path()));
        run(*session, commands::distance("extrude-1", 3, "drag")); // joins the step from before
        run(*session, commands::part("New"));
        desk.now += 60 * SECOND;
        session->tick();
        session->finish_copy();
        session->undo();
        session->undo(); // the drag
        session->undo(); // the extrude
        session->redo();
        session->redo();
        session->undo();
        const auto expected = text(*session);
        const auto path = session->path();
        crash(desk, std::move(session));
        if (file_changed)
            put(path, bytes_of(path) + " ");
        const auto restored = desk.restore();
        EXPECT_EQ(text(*restored.session), expected);
        EXPECT_EQ(restored.left_out, 0u);
        EXPECT_EQ(restored.session->document().next_step(false)->name, "Extrude 1");
        ASSERT_TRUE(restored.session->redo());
        EXPECT_NE(text(*restored.session).find("\"distance\": 3"), std::string::npos);
        ASSERT_TRUE(restored.session->redo());
        EXPECT_EQ(restored.session->document().snapshot()->parts.size(), 2u);
        EXPECT_FALSE(restored.session->redo());
    }
}

// R-APP-008 TC-2
TEST(session, a_damaged_journal_is_replayed_up_to_the_damage) {
    for (const bool cut : {true, false}) {
        Desk desk;
        auto session = desk.open(desk.project("a.hackcad"));
        std::vector<std::string> texts{text(*session)};
        run(*session, commands::extrude("part-1", 1, 1, 1));
        texts.push_back(text(*session));
        for (int i = 2; i <= 20; ++i) {
            desk.now += SECOND;
            run(*session, commands::distance("extrude-1", i + 0.5));
            texts.push_back(text(*session));
        }
        const auto last = desk.now;
        crash(desk, std::move(session));
        const auto journal = desk.kept("journal");
        auto content = bytes_of(journal);
        if (cut) {
            content.resize((content.rfind('\n', content.size() - 2) + content.size()) / 2);
        } else {
            const auto at = content.find("extrude-1", content.find("15.5") - 30);
            content.replace(at, 9, "extrude-9");
        }
        put(journal, content);
        EXPECT_EQ(desk.found()[0].changes, cut ? 19u : 20u);

        const auto restored = desk.restore();
        EXPECT_EQ(text(*restored.session), texts[cut ? 19 : 14]);
        EXPECT_EQ(restored.left_out, cut ? 0u : 6u);
        EXPECT_EQ(restored.last_change, last - (cut ? 1 : 6) * SECOND);
        EXPECT_TRUE(restored.session->state().unsaved);
    }
}

// R-HIST-004 C11: a journal that the version before left behind has the names of then, and says no version of them.
TEST(session, a_journal_with_old_names_of_faces_is_replayed) {
    Desk desk;
    auto session = desk.open(desk.project("a.hackcad"));
    run(*session, commands::extrude("part-1", 40, 20, 10));
    run(*session, commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[],"attachment":{"face":)"
                                               R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}}})"));
    const auto expected = text(*session);
    crash(desk, std::move(session));
    const auto journal = desk.kept("journal");
    auto old = bytes_of(journal);
    const auto replace = [&](const std::string &from, const std::string &to) {
        ASSERT_NE(old.find(from), std::string::npos) << from;
        for (auto at = old.find(from); at != std::string::npos; at = old.find(from, at + to.size()))
            old.replace(at, from.size(), to);
    };
    replace("extrude-1/region(line-1,line-2,line-3,line-4)/end", "extrude-1/profile/end");
    replace("\"naming\":1,", "");
    put(journal, old);
    const auto restored = desk.restore();
    EXPECT_EQ(restored.left_out, 0u);
    EXPECT_EQ(text(*restored.session), expected);
}

TEST(session, the_copy_helps_where_the_file_or_the_journal_does_not) {
    const auto left_behind = [](Desk &desk) {
        auto session = desk.open(desk.project("a.hackcad"));
        run(*session, commands::part("B"));
        run(*session, commands::part("C"));
        desk.now += 60 * SECOND;
        session->tick();
        session->finish_copy();
        run(*session, commands::part("D"));
        const auto result = text(*session);
        crash(desk, std::move(session));
        return result;
    };
    { // The project file is gone.
        Desk desk;
        const auto expected = left_behind(desk);
        std::filesystem::remove(desk.files.folder() / "a.hackcad");
        const auto restored = desk.restore();
        EXPECT_EQ(text(*restored.session), expected);
        EXPECT_EQ(undo_all(*restored.session).size(), 2u) << "only what was done after the copy";
    }
    { // A line before the copy is damaged.
        Desk desk;
        const auto expected = left_behind(desk);
        const auto journal = desk.kept("journal");
        put(journal, replaced_once(bytes_of(journal), "\"create_part\"", "\"create_prat\""));
        EXPECT_EQ(text(*desk.restore().session), expected);
    }
    { // The end of the journal is gone, also what the copy has.
        Desk desk;
        left_behind(desk);
        const auto journal = desk.kept("journal");
        const auto content = bytes_of(journal);
        put(journal, content.substr(0, content.find('\n', content.find('\n') + 1) + 1));
        auto restored = desk.restore();
        EXPECT_EQ(restored.session->document().snapshot()->parts.size(), 3u);
        EXPECT_EQ(restored.left_out, 0u);
        run(*restored.session, commands::part("E"));
        const auto expected = text(*restored.session);
        crash(desk, std::move(restored.session));
        EXPECT_EQ(text(*desk.restore().session), expected);
    }
    { // The file was changed, and there was no copy yet. Nothing is deleted.
        Desk desk;
        const auto path = desk.project("a.hackcad");
        auto session = desk.open(path);
        run(*session, commands::part("B"));
        crash(desk, std::move(session));
        desk.project("a.hackcad");
        put(path, bytes_of(path) + " ");
        const auto result = Session::restore(desk.found().at(0).id, desk.settings());
        ASSERT_TRUE(std::holds_alternative<core::Refusal>(result));
        EXPECT_EQ(desk.found().size(), 1u);
    }
}

TEST(session, finds_the_last_changed_project_first) {
    Desk desk;
    for (const auto *name : {"a.hackcad", "b.hackcad"}) {
        auto session = desk.open(desk.project(name));
        desk.now += SECOND;
        run(*session, commands::part("New"));
        const auto others = desk.found().size();
        crash(desk, std::move(session));
        EXPECT_EQ(desk.found().size(), others + 1);
    }
    std::filesystem::create_directories(desk.recovery.folder() / "HackCAD" / "something else");
    const auto found = desk.found();
    ASSERT_EQ(found.size(), 2u);
    EXPECT_EQ(core::project_name(found[0].path), "b");
    EXPECT_EQ(found[0].last_change, desk.now);
    EXPECT_EQ(found[0].changes, 1u);
    for (const auto &id : std::vector<std::string>{"", ".", "..", "../" + found[0].id, "something else", "nothing"})
        EXPECT_TRUE(std::holds_alternative<core::Refusal>(Session::restore(id, desk.settings()))) << id;
    EXPECT_TRUE(core::find_recoverable(desk.recovery.path("no such folder")).empty());
}

// R-APP-008 TC-4
TEST(session, a_second_window_is_not_a_crash) {
    if (!Process::supported())
        GTEST_SKIP() << "no second program can run here";
    Desk desk;
    const auto path = desk.project("bracket.hackcad"), report = desk.files.path("report");
    std::filesystem::create_directories(desk.recovery.folder() / "HackCAD");
    Process other(HACKCAD_CRASH_CHILD, {"hold", desk.recovery.path("HackCAD"), report, path});
    for (int i = 0; i < 600 && bytes_of(report).empty(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    ASSERT_EQ(bytes_of(report), "open\n");
    EXPECT_TRUE(desk.found().empty());
    other.kill();
    ASSERT_EQ(desk.found().size(), 1u);
    EXPECT_EQ(core::project_name(desk.found()[0].path), "bracket");
    const auto restored = desk.restore();
    EXPECT_TRUE(desk.found().empty()) << "it is open here now";
    EXPECT_EQ(restored.session->document().snapshot()->parts.size(), 2u);
}

// R-APP-008 TC-1. All 50 run at the same time, so that this takes ten seconds and not five minutes.
TEST(session, killed_at_a_random_moment) {
    if (!Process::supported())
        GTEST_SKIP() << "no second program can run here";
    struct Run {
        Temporary folder;
        std::unique_ptr<Process> child;
        std::chrono::milliseconds life{};
    };
    std::vector<Run> runs(50);
    std::mt19937 random(5);
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < runs.size(); ++i) {
        auto &run = runs[i];
        run.life = std::chrono::milliseconds(1000 + random() % 9000);
        run.child = std::make_unique<Process>(
            HACKCAD_CRASH_CHILD, std::vector<std::string>{"work", run.folder.path("recovery"), run.folder.path("report"),
                                                          std::to_string(i + 1)});
    }
    std::vector<std::size_t> order(runs.size());
    for (std::size_t i = 0; i < order.size(); ++i)
        order[i] = i;
    std::sort(order.begin(), order.end(), [&](auto a, auto b) { return runs[a].life < runs[b].life; });
    for (const auto i : order) {
        std::this_thread::sleep_until(start + runs[i].life);
        runs[i].child->kill();
    }

    std::size_t with_copy = 0, total = 0;
    for (std::size_t i = 0; i < runs.size(); ++i) {
        SCOPED_TRACE("seed " + std::to_string(i + 1));
        const auto report = bytes_of(runs[i].folder.path("report"));
        Session reference;
        RandomWork work(static_cast<unsigned>(i + 1));
        const auto look = [&] { // what the document and up to ten undos give
            std::vector<std::string> result{text(reference)};
            int undone = 0;
            for (; undone < 10 && reference.undo(); ++undone)
                result.push_back(text(reference));
            for (; undone > 0; --undone)
                reference.redo();
            return result;
        };
        std::size_t done = 0;
        for (std::size_t from = 0, to; (to = report.find('\n', from)) != std::string::npos; from = to + 1, ++done)
            ASSERT_EQ(work.step(reference), report.substr(from, to - from));
        total += done;

        const auto found = core::find_recoverable(runs[i].folder.path("recovery"));
        if (found.empty()) { // killed before its first change
            EXPECT_EQ(done, 0u);
            continue;
        }
        core::Recovery settings;
        settings.folder = runs[i].folder.path("recovery");
        ASSERT_EQ(found.size(), 1u);
        EXPECT_TRUE(found[0].changes == done || found[0].changes == done + 1) << found[0].changes << " of " << done;
        for (const auto &file : std::filesystem::recursive_directory_iterator(runs[i].folder.folder()))
            with_copy += file.path().extension() == ".hackcad";
        if (found[0].changes > done)
            work.step(reference);
        auto result = Session::restore(found[0].id, settings);
        ASSERT_TRUE(std::holds_alternative<Session::Restored>(result));
        auto &restored = std::get<Session::Restored>(result);
        EXPECT_EQ(restored.left_out, 0u);
        std::vector<std::string> actual{text(*restored.session)};
        for (int n = 0; n < 10 && restored.session->undo(); ++n)
            actual.push_back(text(*restored.session));
        EXPECT_EQ(actual, look());
    }
    EXPECT_GT(with_copy, 10u);
    EXPECT_GT(total, 1000u);
}
