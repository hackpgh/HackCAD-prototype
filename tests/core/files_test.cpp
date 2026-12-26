// The project file (R-APP-004, R-APP-005, R-APP-006).
#include "core/files.h"

#include "core/attach/attachment.h"
#include "core/attach/repair.h"
#include "core/bodies.h"
#include "core/naming/scheme.h"
#include "core/session.h"

#include <chrono>
#include <clocale>
#include <cmath>
#include <fstream>
#include <iterator>
#include <locale>
#include <thread>
#include <utility>

#include <gtest/gtest.h>

#include "commands.h"
#include "process.h"
#include "temporary.h"

namespace {

using core::Session;

// Why a file was not opened; empty when it was.
template <typename T> std::string reason(const std::variant<T, core::Refusal, core::NewerFile> &result) {
    const auto *refusal = std::get_if<core::Refusal>(&result);
    const auto *newer = std::get_if<core::NewerFile>(&result);
    return refusal ? refusal->reason : newer ? newer->reason : "";
}

std::unique_ptr<Session> open_session(const std::string &path, const core::Opening &how = {}) {
    auto opened = Session::open(path, how, {});
    if (reason(opened) != "")
        throw std::runtime_error(reason(opened));
    return std::get<std::unique_ptr<Session>>(std::move(opened));
}

void run(Session &session, const std::string &command) {
    const auto result = session.execute(command);
    if (const auto *refusal = std::get_if<core::Refusal>(&result))
        FAIL() << command << ": " << refusal->reason;
}

void save(Session &session, const std::string &path) {
    const auto refusal = session.save(path);
    ASSERT_FALSE(refusal) << refusal->reason;
}

// What is in an entry of a project file; throws when it is not there.
std::string entry(const std::string &path, const std::string &name) {
    const auto list = std::get<std::vector<zip::Entry>>(zip::read(bytes_of(path)));
    for (const auto &item : list)
        if (item.name == name)
            return std::get<std::string>(zip::unpack(item, 1 << 30));
    throw std::runtime_error("no " + name);
}

// Puts other entries into a project file: one that is there already is replaced, or removed when it has no content.
void edit(const std::string &path, const std::vector<zip::Entry> &changes) {
    auto list = std::get<std::vector<zip::Entry>>(zip::read(bytes_of(path)));
    for (const auto &change : changes) {
        std::erase_if(list, [&](const auto &item) { return item.name == change.name; });
        if (!change.data.empty())
            list.push_back(change);
    }
    put(path, zip::write(list));
}

double volume(const Session &session, const std::string &body) {
    const auto shape = core::shape(*session.document().snapshot(), body);
    return kernel::measure(**shape)->volume;
}

std::string text(const Session &session) { return core::write(*session.document().snapshot()); }

std::string replaced(std::string text, const std::string &from, const std::string &to) {
    const auto at = text.find(from);
    if (at == std::string::npos)
        throw std::runtime_error("no " + from);
    return text.replace(at, from.size(), to);
}

std::vector<std::string> lines(const std::string &text) {
    std::vector<std::string> result{""};
    for (const char c : text) {
        if (c == '\n')
            result.emplace_back();
        else
            result.back() += c;
    }
    return result;
}

// A disk that stops after some bytes of every write.
struct FailingDisk : disk::Disk {
    std::errc error = std::errc::no_space_on_device;
    std::error_code write(std::FILE *file, std::string_view bytes) override {
        Disk::write(file, bytes.substr(0, bytes.size() / 2));
        return std::make_error_code(error);
    }
};

// Deflate that repeats one space as often as needed: a first one, then copies of 258.
std::string many_spaces(std::size_t copies) {
    std::string result;
    unsigned bits = 0;
    int used = 0;
    const auto add = [&](unsigned value, int count) {
        for (int i = 0; i < count; ++i) {
            bits |= (value >> i & 1) << used;
            if (++used == 8) {
                result += static_cast<char>(static_cast<unsigned char>(bits));
                bits = 0;
                used = 0;
            }
        }
    };
    add(1, 1);
    add(1, 2);
    add(0x0A, 8); // 01010000, a space, with the first bit first
    for (std::size_t i = 0; i < copies; ++i) {
        add(0xA3, 8); // 11000101, 258 bytes
        add(0, 5);    // of the one before
    }
    add(0, 7);
    add(0, 7);
    return result;
}

} // namespace

// R-APP-004 TC-1
TEST(files, save_and_reopen) {
    Temporary folder;
    const auto path = folder.path("Kiste \xC3\xA4\xE2\x82\xAC.hackcad"); // a name that needs UTF-8
    Session first;
    run(first, commands::part("Gr\xC3\xB6\xC3\x9F" "e \\\" \\n"));
    run(first, commands::extrude("part-1", 40, 20, 10));
    run(first, commands::extrude("part-1", 36, 16, 8));
    save(first, path);
    EXPECT_FALSE(first.state().unsaved);

    const auto manifest = json::parse(entry(path, "manifest.json")).value();
    EXPECT_EQ(*manifest.member("formatVersion")->as<double>(), core::current_format().version());
    EXPECT_EQ(*manifest.member("appVersion")->as<std::string>(), "0.1.0");
    EXPECT_EQ(*manifest.member("units")->as<std::string>(), "mm");
    EXPECT_EQ(*manifest.member("projectType")->as<std::string>(), "print3d");
    EXPECT_EQ(*manifest.member("basedOn")->as<std::string>(), "print3d");
    const auto saved = entry(path, "document.json");
    EXPECT_NE(saved.find("\"extrude-1\""), std::string::npos);
    EXPECT_NE(saved.find("\"extrude-2\""), std::string::npos);
    EXPECT_EQ(entry(path, "library/"), "");

    const auto check = [&] {
        const auto second = open_session(path);
        EXPECT_EQ(text(*second), saved);
        EXPECT_EQ(text(*second), text(first));
        EXPECT_NEAR(volume(*second, "extrude-1"), 8000, 0.08);
        EXPECT_NEAR(volume(*second, "extrude-2"), 4608, 0.04);
        EXPECT_EQ(second->document().events()[0].member("added")->as<json::Array>()->size(), 3u);
        EXPECT_FALSE(second->undo()) << "the undo list is not stored";
    };
    check();
    edit(path, {zip::pack("cache/extrude-1", "from another HackCAD")});
    check();
    auto damaged = zip::pack("cache/extrude-1", "from another HackCAD");
    damaged.data[3] ^= 1;
    edit(path, {damaged});
    check();
    edit(path, {zip::pack("cache/extrude-1", "")});
    check();
}

// R-APP-004 C3, as far as there can be templates: their copies stay in the file.
TEST(files, the_library_folder_is_kept) {
    Temporary folder;
    const auto path = folder.path("a.hackcad");
    Session first;
    save(first, path);
    edit(path, {zip::pack("library/screw.json", "{\"length\": 10}\n")});
    const auto second = open_session(path);
    run(*second, commands::part("Box"));
    save(*second, path);
    EXPECT_EQ(entry(path, "library/screw.json"), "{\"length\": 10}\n");
}

// R-APP-004 TC-3
TEST(files, damaged_and_hostile_files) {
    Temporary folder;
    Session project;
    save(project, folder.path("good.hackcad"));
    const auto good = bytes_of(folder.path("good.hackcad"));
    auto bomb = zip::pack("document.json", "x");
    bomb.method = 8;
    bomb.data = many_spaces(4'270'000);
    bomb.size = 4'270'000u * 258 + 1; // 1.1 GB
    auto liar = bomb;
    liar.size = 1000;
    const std::string manifest = entry(folder.path("good.hackcad"), "manifest.json");
    const struct {
        std::string name;
        std::vector<zip::Entry> changes; // none for a file that is no zip
        const char *named;
    } cases[] = {
        {"a.hackcad", {}, "not a zip file"},
        {"b.hackcad", {zip::pack("document.json", "")}, "document.json is missing"},
        {"c.hackcad", {zip::pack("manifest.json", manifest.substr(0, manifest.size() / 2))}, "manifest.json is damaged"},
        {"d.hackcad", {zip::pack("../../evil.txt", "evil")}, "../../evil.txt"},
        {"e.hackcad", {bomb}, "document.json is too large"},
        {"f.hackcad", {liar}, "document.json is damaged"},
        {"g.hackcad", {zip::pack("manifest.json", "")}, "manifest.json is missing"},
        {"h.hackcad", {zip::pack("manifest.json", "{}")}, "`formatVersion`"},
        {"i.hackcad", {zip::pack("manifest.json", R"({"formatVersion":-1,"appVersion":"1","units":"mm"})")}, "`formatVersion`"},
        {"j.hackcad", {zip::pack("manifest.json", R"({"formatVersion":0,"appVersion":"1","units":"yd"})")}, "`units`"},
        {"m.hackcad", {zip::pack("manifest.json", replaced(manifest, "\"basedOn\": \"print3d\"", "\"basedOn\": \"jewelry\""))}, "`basedOn`"},
        {"n.hackcad", {zip::pack("manifest.json", replaced(manifest, "\"units\": \"mm\"", "\"units\": \"in\""))}, "`units`"},
        {"k.hackcad", {zip::pack("document.json", "[]")}, "document.json is damaged"},
        {"l.hackcad", {zip::pack("document.json", "{}")}, "`lastNumbers`"},
    };
    for (const auto &c : cases) {
        const auto path = folder.path(c.name);
        put(path, c.changes.empty() ? "Just some text.\n" : good);
        if (!c.changes.empty())
            edit(path, c.changes);
        const auto before = zip::crc32(bytes_of(path));
        const auto files = folder.names().size();
        const auto said = reason(core::open(path));
        EXPECT_TRUE(said.starts_with(c.name + " can't be opened: ")) << said;
        EXPECT_NE(said.find(c.named), std::string::npos) << said;
        EXPECT_EQ(zip::crc32(bytes_of(path)), before);
        EXPECT_EQ(folder.names().size(), files);
    }
    EXPECT_FALSE(std::filesystem::exists(folder.folder().parent_path().parent_path() / "evil.txt"));
    EXPECT_NE(reason(core::open(folder.path("missing.hackcad"))).find("missing.hackcad"), std::string::npos);
    EXPECT_NE(reason(core::open(disk::utf8(folder.folder()))).find("folder"), std::string::npos);
}

// R-APP-005 TC-1
TEST(files, small_changes_make_small_differences) {
    Temporary folder;
    const auto path = folder.path("a.hackcad");
    Session session;
    run(session, commands::part("Box"));
    for (int i = 0; i < 10; ++i)
        run(session, commands::extrude("part-1", 40, 20, 10));
    save(session, path);
    const auto whole = bytes_of(path), first = entry(path, "document.json");
    save(session, path);
    EXPECT_EQ(bytes_of(path), whole);
    run(session, commands::distance("extrude-5", 12));
    save(session, path);

    EXPECT_EQ(first.find('\r'), std::string::npos);
    const auto before = lines(first), after = lines(entry(path, "document.json"));
    ASSERT_EQ(before.size(), after.size());
    std::size_t entries = 0, inside = 0;
    for (std::size_t i = 0; i < before.size(); ++i) {
        if (before[i].find("\"id\": \"extrude-") != std::string::npos)
            inside = before[i].find("extrude-5\"") != std::string::npos ? i : 0, ++entries;
        if (before[i] != after[i]) {
            EXPECT_TRUE(inside && i - inside < 8) << before[i];
            EXPECT_NE(after[i].find("\"distance\": 12"), std::string::npos) << after[i];
        }
    }
    EXPECT_EQ(entries, 10u);
    EXPECT_NE(before, after);
}

// R-APP-005 TC-2
TEST(files, numbers_survive_in_any_language) {
    struct Comma : std::numpunct<char> {
        char do_decimal_point() const override { return ','; }
        char do_thousands_sep() const override { return '.'; }
        std::string do_grouping() const override { return "\3"; }
    };
    struct German {
        std::locale before = std::locale::global(std::locale(std::locale::classic(), new Comma));
        std::string c_before = std::setlocale(LC_ALL, nullptr);
        German() {
            for (const auto *name : {"de_DE.UTF-8", "de_DE", "de-DE"}) // not on every computer
                if (std::setlocale(LC_ALL, name))
                    break;
        }
        ~German() {
            std::locale::global(before);
            std::setlocale(LC_ALL, c_before.c_str());
        }
    } german;

    Temporary folder;
    const auto path = folder.path("a.hackcad");
    core::Project project;
    const double values[] = {0.1, 1.0 / 3, 25.4 * 23 / 32, 1e-9, 123456.789};
    json::Array list;
    for (const double value : values)
        list.push_back({value});
    project.model.unknown.emplace("numbers", json::Value{list}); // no setting of a feature may be as small as 1e-9
    Session first(std::move(project));
    run(first, commands::part("Box"));
    run(first, R"({"schema":1,"id":"x","type":"add_extrude","args":{"part":"part-1","width":0.1,)"
               R"("depth":0.3333333333333333,"distance":18.25625}})");
    save(first, path);
    const auto second = open_session(path);
    const auto &read = *second->document().snapshot()->unknown.at("numbers").as<json::Array>();
    for (std::size_t i = 0; i < std::size(values); ++i)
        EXPECT_EQ(*read[i].as<double>(), values[i]);
    const auto &params = second->document().snapshot()->parts[0]->features[0]->params;
    EXPECT_EQ(*params.at("width").as<double>(), 0.1);
    EXPECT_EQ(*params.at("depth").as<double>(), 1.0 / 3);
    const auto saved = entry(path, "document.json");
    EXPECT_NE(saved.find("\"width\": 0.1"), std::string::npos);
    EXPECT_EQ(saved.find("0,1"), std::string::npos);
    EXPECT_NE(saved.find("123456.789"), std::string::npos);
}

// R-APP-005 TC-3
TEST(files, unknown_data_is_kept) {
    Temporary folder;
    const auto path = folder.path("a.hackcad");
    Session first;
    run(first, commands::part("Box"));
    run(first, commands::extrude("part-1", 1, 2, 3));
    run(first, commands::extrude("part-1", 4, 5, 6));
    save(first, path);
    auto document = entry(path, "document.json"), manifest = entry(path, "manifest.json");
    document = replaced(document, "\"name\": \"Extrude 2\"", "\"futureFlag\": true, \"name\": \"Extrude 2\"");
    document = replaced(document, "\"width\": 4", "\"twist\": {\"angle\": 3}, \"width\": 4");
    document = replaced(document, "\"name\": \"Box\"", "\"colour\": \"red\", \"name\": \"Box\"");
    document = replaced(document, "\"lastNumbers\": {", "\"futureList\": [1, 2], \"lastNumbers\": {\"future_step\": 7,");
    document = replaced(document, "\"features\": [",
                        "\"features\": [{\"id\": \"future_step-7\", \"type\": \"future_step\", \"name\": \"F\", \"params\": {\"r\": 1}},");
    manifest = replaced(manifest, "{", "{\"futureNote\": \"hello\",");
    std::string data;
    for (int i = 0; i < 64; ++i)
        data += static_cast<char>(static_cast<unsigned char>(i * 5));
    edit(path, {zip::pack("manifest.json", manifest), zip::pack("document.json", document),
                zip::pack("future/data.bin", data)});

    const auto second = open_session(path);
    run(*second, commands::distance("extrude-1", 9));
    run(*second, commands::distance("extrude-2", 7));
    const auto refused = second->execute(commands::distance("future_step-7", 9));
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(refused));
    EXPECT_FALSE(core::shape(*second->document().snapshot(), "future_step-7"));
    save(*second, path);
    auto expected = json::parse(replaced(replaced(document, "\"distance\": 3", "\"distance\": 9"), "\"distance\": 6",
                                         "\"distance\": 7"));
    ASSERT_TRUE(expected);
    EXPECT_EQ(entry(path, "document.json"), json::write_lines(*expected));
    EXPECT_EQ(entry(path, "manifest.json"), json::write_lines(*json::parse(manifest)));
    EXPECT_EQ(entry(path, "future/data.bin"), data);
}

// R-APP-005 TC-4
TEST(files, a_failed_save_harms_nothing) {
    Temporary folder;
    const auto path = folder.path("bracket.hackcad");
    FailingDisk disk;
    core::Recovery settings;
    settings.disk = &disk;
    Session project;
    save(project, path);
    const auto before = zip::crc32(bytes_of(path));
    {
        auto opened = Session::open(path, {}, settings);
        auto &session = *std::get<std::unique_ptr<Session>>(opened);
        run(session, commands::part("New"));
        for (const auto &[error, named] : {std::pair{std::errc::no_space_on_device, "the disk is full"},
                                           {std::errc::permission_denied, "no permission"}}) {
            disk.error = error;
            const auto refusal = session.save(path);
            ASSERT_TRUE(refusal);
            EXPECT_NE(refusal->reason.find(named), std::string::npos) << refusal->reason;
            EXPECT_EQ(zip::crc32(bytes_of(path)), before);
            EXPECT_EQ(folder.names().size(), 1u) << "a temporary file is left";
            EXPECT_TRUE(session.state().unsaved);
        }
    }
    EXPECT_EQ(zip::crc32(bytes_of(path)), before);
    EXPECT_EQ(reason(core::open(path)), "");
}

// R-APP-005 TC-4, the half-saved file of a killed program
TEST(files, a_killed_save_harms_nothing) {
    if (!Process::supported())
        GTEST_SKIP() << "no second program can run here";
    Temporary folder;
    const auto path = folder.path("bracket.hackcad"), report = folder.path("report");
    Session project;
    save(project, path);
    const auto before = zip::crc32(bytes_of(path));
    Process child(HACKCAD_CRASH_CHILD, {"save", path, report});
    for (int i = 0; i < 600 && bytes_of(report).empty(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(bytes_of(report), "half\n");
    child.kill();
    EXPECT_EQ(zip::crc32(bytes_of(path)), before);
    EXPECT_EQ(reason(core::open(path)), "");
}

// R-APP-005 C5 with the real disk
TEST(files, a_file_that_cannot_be_written_stays) {
    Temporary folder;
    const auto path = folder.path("a.hackcad");
    Session session;
    save(session, path);
    const auto before = bytes_of(path);
    run(session, commands::part("New"));
    std::filesystem::permissions(disk::native(path), std::filesystem::perms::owner_read);
    auto refusal = session.save(path);
    std::filesystem::permissions(disk::native(path), std::filesystem::perms::owner_all);
    ASSERT_TRUE(refusal);
    EXPECT_NE(refusal->reason.find("no permission"), std::string::npos) << refusal->reason;
    EXPECT_EQ(bytes_of(path), before);
    refusal = session.save(folder.path("no_such_folder/a.hackcad"));
    ASSERT_TRUE(refusal);
    EXPECT_NE(refusal->reason.find("does not exist"), std::string::npos) << refusal->reason;
    EXPECT_EQ(folder.names().size(), 1u);
    save(session, path);
    EXPECT_NE(bytes_of(path), before);
}

// R-APP-908: not every system does this by itself; what is open and what was left behind depends on it (R-APP-008)
TEST(files, a_lock_is_held_once) {
    Temporary folder;
    const auto path = disk::native(folder.path("lock")), other = disk::native(folder.path("other"));
    EXPECT_FALSE(disk::Lock::take(path, false)) << "there is no file";
    auto first = disk::Lock::take(path, true);
    ASSERT_TRUE(first);
    EXPECT_FALSE(disk::Lock::take(path, true));
    EXPECT_TRUE(disk::Lock::take(other, true));
    auto moved = std::move(first);
    EXPECT_FALSE(disk::Lock::take(path, false));
    moved.reset();
    EXPECT_TRUE(disk::Lock::take(path, false));
}

#ifdef _WIN32
// R-APP-005 C5, a file that another program holds
TEST(files, a_locked_file_stays) {
    Temporary folder;
    const auto path = folder.path("a.hackcad");
    Session session;
    save(session, path);
    const auto lock = disk::Lock::take(disk::native(path), false);
    ASSERT_TRUE(lock);
    const auto refusal = session.save(path);
    ASSERT_TRUE(refusal);
    EXPECT_NE(refusal->reason.find("another program"), std::string::npos) << refusal->reason;
}
#else
TEST(files, a_link_stays_a_link_and_access_rights_stay) {
    Temporary folder;
    const auto path = folder.path("a.hackcad"), link = folder.path("link.hackcad");
    Session session;
    save(session, path);
    std::filesystem::permissions(path, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
    std::filesystem::create_symlink(path, link);
    run(session, commands::part("New"));
    save(session, link);
    EXPECT_TRUE(std::filesystem::is_symlink(link));
    EXPECT_EQ(bytes_of(path), bytes_of(link));
    EXPECT_EQ(reason(core::open(path)), "");
    EXPECT_EQ(std::filesystem::status(path).permissions(),
              std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
}
#endif

// R-APP-006 TC-1. A new format version needs a new sample: files that people have are of that version.
TEST(files, every_released_format_still_opens) {
    const auto version = core::current_format().version();
    ASSERT_EQ(core::current_format().upgrades.size(), static_cast<std::size_t>(version));
    for (int i = 0; i <= version; ++i) {
        const auto name = HACKCAD_SAMPLES "/v" + std::to_string(i);
        const auto sample = open_session(name + ".hackcad");
        const auto volumes = json::parse(bytes_of(name + ".json"));
        ASSERT_TRUE(volumes) << name;
        for (const auto &[body, expected] : *volumes->as<json::Object>())
            EXPECT_NEAR(volume(*sample, body), *expected.as<double>(), *expected.as<double>() * 1e-5) << name << body;
        EXPECT_EQ(*json::parse(entry(name + ".hackcad", "manifest.json"))->member("formatVersion")->as<double>(), i);
    }
    EXPECT_EQ(text(*open_session(HACKCAD_SAMPLES "/rezipped.hackcad")), text(*open_session(HACKCAD_SAMPLES "/v0.hackcad")));
}

// The upgrade to version 2: the names of faces follow the rules of now (R-HIST-004.C11, TC-6). The sample was made by the
// version before: sketches on faces, projected edges, and one sketch whose face was gone already.
TEST(files, names_of_faces_from_before_there_were_versions_of_them) {
    Temporary folder;
    const auto path = folder.path("old.hackcad");
    put(path, bytes_of(HACKCAD_SAMPLES "/v1-names.hackcad"));
    ASSERT_NE(entry(path, "document.json").find("extrude-1/profile/end"), std::string::npos);
    auto session = open_session(path);
    EXPECT_FALSE(session->state().unsaved) << "opening is no change";
    const auto check = [&] {
        const auto model = session->document().snapshot();
        const auto written = core::write(*model);
        EXPECT_EQ(written.find("/profile/"), std::string::npos);
        const auto face = [&](const std::string &sketch) { return core::attach::place_of(*model, *core::attach::feature_of(*model, sketch)); };
        EXPECT_FALSE(face("sketch-1").lost);
        EXPECT_NEAR(face("sketch-1").face.plane.origin.z, 10, 1e-9);
        EXPECT_FALSE(face("sketch-2").lost);
        EXPECT_NEAR(face("sketch-2").face.plane.origin.y, 40, 1e-9);
        EXPECT_TRUE(face("sketch-3").lost) << "was lost before";
        EXPECT_NEAR(face("sketch-3").face.plane.origin.z, 8, 1e-9);
        EXPECT_FALSE(face("sketch-4").lost);
    };
    check();
    const auto upgraded = text(*session);
    const auto repair = core::attach::read_repair(*session, *json::parse(R"({"feature":"sketch-1"})"));
    EXPECT_EQ(json::write(*repair.member("missing")), "[]") << "every projected edge has its source";
    save(*session, path);
    EXPECT_EQ(*json::parse(entry(path, "manifest.json"))->member("naming")->as<double>(), naming::current_scheme().version());
    EXPECT_TRUE(std::filesystem::exists(disk::native(folder.path("old.v1.hackcad")))) << "the old file is kept";
    session = open_session(path);
    EXPECT_EQ(text(*session), upgraded);
    check();
}

// Names of rules that come later are not understood, and never taken for something else.
TEST(files, names_of_a_later_version_are_followed) {
    auto later = naming::current_scheme();
    later.upgrades.push_back([](const std::string &path) {
        const auto at = path.rfind("/side");
        return at == std::string::npos ? path : path.substr(0, at) + "/wall";
    });
    core::Opening how;
    how.names = &later;
    const auto session = open_session(HACKCAD_SAMPLES "/v2.hackcad", how);
    EXPECT_NE(text(*session).find("extrude-1/line-3/wall"), std::string::npos);
    EXPECT_EQ(text(*session).find("line-3/side"), std::string::npos);
}

// The upgrade to version 1: the one unit for inches becomes fractions, and the projects get a type.
TEST(files, projects_from_before_there_were_types) {
    Temporary folder;
    const auto path = folder.path("old.hackcad");
    put(path, bytes_of(HACKCAD_SAMPLES "/v0.hackcad"));
    auto session = open_session(path);
    EXPECT_EQ(session->document().snapshot()->units, core::Units::mm);
    EXPECT_EQ(session->document().snapshot()->type, "print3d");
    edit(path, {zip::pack("manifest.json", R"({"appVersion":"0.1.0","formatVersion":0,"units":"in"})")});
    session = open_session(path);
    const auto model = session->document().snapshot();
    EXPECT_EQ(model->units, core::Units::inch_fractions);
    EXPECT_EQ(model->type, "woodworking");
    EXPECT_EQ(model->based_on, "woodworking");
    save(*session, path);
    EXPECT_EQ(*json::parse(entry(path, "manifest.json"))->member("units")->as<std::string>(), "in_fractions");
    EXPECT_TRUE(std::filesystem::exists(disk::native(folder.path("old.v0.hackcad"))));
}

namespace {

// A format of the future, two versions later: parts were called items, and got a note.
core::Format later_format() {
    return {{[](core::Contents contents) {
                 contents.document["parts"] = contents.document.at("items");
                 contents.document.erase("items");
                 return contents;
             },
             [](core::Contents contents) {
                 contents.document["note"] = {"upgraded"};
                 return contents;
             }}};
}

} // namespace

// R-APP-006 C1 and C2, with a format that has versions before it
TEST(files, upgrades_run_in_order) {
    Temporary folder;
    const auto path = folder.path("old.hackcad");
    Session first;
    run(first, commands::part("Box"));
    save(first, path);
    edit(path, {zip::pack("document.json", replaced(entry(path, "document.json"), "\"parts\"", "\"items\"")),
                zip::pack("manifest.json", R"({"formatVersion": 0, "appVersion": "0.1.0", "units": "mm", "projectType": "print3d", "basedOn": "print3d"})")});
    const auto before = bytes_of(path);
    const auto format = later_format();
    core::Opening how;
    how.format = &format;
    auto opened = core::open(path, how);
    ASSERT_EQ(reason(opened), "");
    auto &project = std::get<core::Project>(opened);
    EXPECT_EQ(project.model.parts.size(), 1u);
    EXPECT_EQ(*project.model.unknown.at("note").as<std::string>(), "upgraded");
    EXPECT_EQ(bytes_of(path), before) << "only the memory is upgraded";

    // R-APP-006 TC-2
    const auto changed = [&](const std::string &name) {
        Session session(project);
        run(session, commands::part(name));
        return core::pack(*session.document().snapshot(), project.extras.get(), format);
    };
    ASSERT_FALSE(core::save(changed("New"), path));
    EXPECT_EQ(*json::parse(entry(path, "manifest.json"))->member("formatVersion")->as<double>(), 2);
    EXPECT_EQ(bytes_of(folder.path("old.v0.hackcad")), before);
    ASSERT_FALSE(core::save(changed("Newer"), path));
    EXPECT_EQ(bytes_of(folder.path("old.v0.hackcad")), before);
    EXPECT_EQ(folder.names().size(), 2u);

    // Another old file of that name does not cost the copy of the first one.
    const auto other = replaced(before, "Box", "Bag");
    put(path, other);
    ASSERT_FALSE(core::save(changed("New"), path));
    EXPECT_EQ(bytes_of(folder.path("old.v0.hackcad")), before);
    EXPECT_EQ(bytes_of(folder.path("old.v0-2.hackcad")), other);
    put(path, other);
    ASSERT_FALSE(core::save(changed("New"), path));
    EXPECT_EQ(folder.names().size(), 3u);
}

// R-APP-006 TC-3
TEST(files, a_newer_file_asks_first_and_keeps_its_version) {
    Temporary folder;
    const auto path = folder.path("a.hackcad");
    const double newer = core::current_format().version() + 1;
    Session first;
    run(first, commands::part("Box"));
    save(first, path);
    edit(path, {zip::pack("manifest.json", json::write({json::Object{{"formatVersion", {newer}},
                                                                     {"appVersion", {"9.9"}},
                                                                     {"units", {"mm"}},
                                                                     {"projectType", {"print3d"}},
                                                                     {"basedOn", {"print3d"}},
                                                                     {"future", {true}}}}))});
    const auto refused = core::open(path);
    const auto *problem = std::get_if<core::NewerFile>(&refused);
    ASSERT_TRUE(problem);
    EXPECT_EQ(problem->app_version, "9.9");
    EXPECT_NE(problem->reason.find("9.9"), std::string::npos);

    core::Opening how;
    how.even_if_newer = true;
    const auto second = open_session(path, how);
    run(*second, commands::part("New"));
    save(*second, path);
    const auto manifest = json::parse(entry(path, "manifest.json")).value();
    EXPECT_EQ(*manifest.member("formatVersion")->as<double>(), newer);
    EXPECT_EQ(*manifest.member("appVersion")->as<std::string>(), "9.9");
    EXPECT_TRUE(*manifest.member("future")->as<bool>());
    EXPECT_EQ(folder.names().size(), 1u);
}

// R-TYPE-007 TC-1
TEST(files, another_type_changes_only_the_type) {
    Temporary folder;
    const auto path = folder.path("shelf.hackcad"), changed = folder.path("changed.hackcad");
    core::Project project;
    project.model.type = project.model.based_on = "woodworking";
    project.model.units = core::Units::inch_fractions;
    Session session(project, "", {});
    run(session, commands::part("Shelf"));
    for (const double width : {914.4, 34.925, 18.25625})
        run(session, commands::extrude("part-1", width, 298.45, 18.25625));
    save(session, path);

    run(session, commands::make("set_type", R"({"type":"print3d","basedOn":"print3d","toolSets":["motion","motion"]})"));
    EXPECT_EQ(session.document().log().size(), 5u);
    save(session, changed);
    // The bodies keep the process they had (R-FAB-001 C4), which is written as it is no longer the usual one; nothing else changes.
    auto document = *json::parse(entry(changed, "document.json"))->as<json::Object>();
    EXPECT_EQ(json::write(document.at("print")), R"({"bodies":[{"body":"extrude-1","process":"cut"},{"body":"extrude-2","process":"cut"},{"body":"extrude-3","process":"cut"}]})");
    document.erase("print");
    EXPECT_EQ(json::write(json::Value{document}), json::write(*json::parse(entry(path, "document.json"))));
    auto before = *json::parse(entry(path, "manifest.json"))->as<json::Object>();
    const auto after = *json::parse(entry(changed, "manifest.json"))->as<json::Object>();
    EXPECT_EQ(json::write(after.at("units")), "\"in_fractions\"") << "the units are the project's own";
    EXPECT_EQ(json::write(after.at("toolSets")), R"(["motion"])");
    for (const auto *member : {"projectType", "basedOn", "toolSets"})
        before.insert_or_assign(member, after.at(member));
    EXPECT_EQ(json::write({before}), json::write({after}));

    EXPECT_EQ(session.document().next_step(true)->name, "Project type");
    ASSERT_TRUE(session.undo());
    save(session, changed);
    EXPECT_EQ(bytes_of(changed), bytes_of(path));
    ASSERT_TRUE(session.redo());
    run(session, commands::make("set_type", R"({"type":"print3d","basedOn":"print3d","toolSets":[]})"));
    EXPECT_EQ(session.document().next_step(true)->name, "Tool sets");
    save(session, changed);
    EXPECT_EQ(entry(changed, "manifest.json").find("toolSets"), std::string::npos);
    EXPECT_EQ(open_session(changed)->document().snapshot()->type, "print3d");
}
