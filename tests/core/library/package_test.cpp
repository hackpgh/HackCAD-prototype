// Signed library packages (R-APP-019): genuine ones go in, changed, unsigned and unknown ones do not, data only, all or
// nothing, no downgrade without the admin. The packages in packages/ are made by tools/sign_package.py fixtures with two
// test keys whose private halves were thrown away; the signatures are checked by the system, as in the app.
#include "../temporary.h"

#include "core/disk.h"
#include "core/library/package.h"
#include "core/library/part.h"
#include "package_signature.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

std::string fixture(const std::string &name) { return bytes_of(std::string(HACKCAD_PACKAGES) + "/" + name); }

// The key of a .key file, read as package_keys reads it from the space's folder.
std::optional<std::string> key_of(const std::string &text) {
    Temporary space;
    std::filesystem::create_directories(space.folder() / "keys");
    put(space.path("keys/k.key"), text);
    const auto keys = library::package_keys(space.path(""));
    if (keys.empty())
        return std::nullopt;
    return keys.back().public_key;
}

/** The test key, as the app would have it built in. */
library::PackageOptions with_test_key() {
    library::PackageOptions options;
    options.keys.push_back({.id = "test", .public_key = *key_of(fixture("test.key"))});
    options.check = package_signature::verify;
    return options;
}

/** Every file below a folder with its bytes, to see that nothing changed. */
std::map<std::string, std::string> snapshot(const std::filesystem::path &folder) {
    std::map<std::string, std::string> files;
    for (const auto &file : std::filesystem::recursive_directory_iterator(folder))
        if (file.is_regular_file())
            files[disk::utf8(std::filesystem::relative(file.path(), folder))] = bytes_of(disk::utf8(file.path()));
    return files;
}

/** A member's folder with library 1.0 installed. */
class Installed {
  public:
    Installed() {
        std::filesystem::create_directories(root.folder() / "library");
        const auto outcome = library::install_package(library(), fixture("demo-1.0.hcpackage"), with_test_key());
        if (outcome.kind != library::PackageOutcome::Kind::installed)
            throw std::runtime_error(outcome.reason);
        before = snapshot(root.folder());
    }
    std::string library() const { return root.path("library"); }
    std::map<std::string, std::string> now() const { return snapshot(root.folder()); }

    Temporary root;
    std::map<std::string, std::string> before;
};

std::string changed_at(std::string package, std::size_t at) {
    package[at] = static_cast<char>(package[at] ^ 0x01);
    return package;
}

} // namespace

// R-APP-019 TC-1, C1, C2: the genuine package goes in; changed, unsigned and unknown ones are refused with the reason and
// library 1.0 stays byte for byte; once the admin adds the other key, its package goes in.
TEST(library_package, genuine_changed_and_unknown) {
    using Kind = library::PackageOutcome::Kind;
    const auto newer = fixture("demo-1.1.hcpackage");
    {
        Installed member;
        const auto outcome = library::install_package(member.library(), newer, with_test_key());
        EXPECT_EQ(outcome.kind, Kind::installed) << outcome.reason;
        EXPECT_EQ(outcome.version, "1.1");
        EXPECT_EQ(library::installed_version(member.library(), "demo"), "1.1");
    }
    for (const auto at : {std::size_t{0}, newer.size() / 2, newer.size() - 2, newer.size() - 1}) {
        Installed member;
        const auto outcome = library::install_package(member.library(), changed_at(newer, at), with_test_key());
        EXPECT_EQ(outcome.kind, Kind::refused) << at;
        EXPECT_EQ(outcome.reason, "The package was changed after it was signed.") << at;
        EXPECT_EQ(member.now(), member.before) << at;
    }
    {
        Installed member;
        const auto outcome = library::install_package(member.library(), newer.substr(0, newer.rfind("\nHackCAD signature")), with_test_key());
        EXPECT_EQ(outcome.reason, "The package is not signed, so where it comes from cannot be checked.");
        EXPECT_EQ(member.now(), member.before);
    }
    Installed member;
    const auto other = fixture("demo-1.1-other.hcpackage");
    auto outcome = library::install_package(member.library(), other, with_test_key());
    EXPECT_EQ(outcome.reason, "The package is signed by an unknown signer (key \"other\"). The space's admin can add the key to the folder keys.");
    EXPECT_EQ(member.now(), member.before);
    // The admin adds the key to the space's folder.
    Temporary space;
    std::filesystem::create_directories(space.folder() / "keys");
    put(space.path("keys/other.key"), fixture("other.key"));
    auto options = with_test_key();
    options.keys = library::package_keys(space.path(""));
    ASSERT_EQ(options.keys.size(), 1u);
    EXPECT_EQ(options.keys[0].id, "other");
    outcome = library::install_package(member.library(), other, options);
    EXPECT_EQ(outcome.kind, Kind::installed) << outcome.reason;
}

// R-APP-019 TC-2, C3: a script or a link in a package refuses it, naming the file.
TEST(library_package, data_only) {
    Installed member;
    auto outcome = library::install_package(member.library(), fixture("script.hcpackage"), with_test_key());
    EXPECT_EQ(outcome.reason, "\"run.sh\" is not library data. A package holds only part files (.json).");
    outcome = library::install_package(member.library(), fixture("link.hcpackage"), with_test_key());
    EXPECT_EQ(outcome.reason, "\"passwd.json\" is a link. A package holds no links.");
    EXPECT_EQ(member.now(), member.before);
}

// R-APP-019 TC-2, C4: an installation that stops after half the files leaves 1.0 complete after a restart; so does one that
// stops after the old copy was set aside.
TEST(library_package, all_or_nothing) {
    Installed member;
    auto options = with_test_key();
    options.after_file = [](std::size_t written) {
        if (written == 2) // of 4
            throw std::runtime_error("the computer went off");
    };
    EXPECT_THROW(library::install_package(member.library(), fixture("demo-1.1.hcpackage"), options), std::runtime_error);
    library::recover_packages(member.library()); // the restart
    EXPECT_EQ(member.now(), member.before);
    const auto loaded = library::load_library("", member.root.path(""));
    ASSERT_NE(library::find_part(loaded, "demo-bearing"), nullptr);
    EXPECT_EQ(library::find_part(loaded, "demo-bearing")->name, "Demo bearing 1.0");
    EXPECT_EQ(library::find_part(loaded, "demo-washer"), nullptr);
    EXPECT_TRUE(loaded.faulty.empty());

    const auto folder = member.root.folder() / "library";
    std::filesystem::rename(folder / "demo", folder / ".demo.old");
    std::filesystem::create_directories(folder / ".demo.new");
    library::recover_packages(member.library());
    EXPECT_EQ(member.now(), member.before);
}

// R-APP-019 TC-2, C5: an older package asks first, and goes in once the admin confirms.
TEST(library_package, no_downgrade_without_the_admin) {
    Installed member;
    const auto older = fixture("demo-0.9.hcpackage");
    auto options = with_test_key();
    auto outcome = library::install_package(member.library(), older, options);
    EXPECT_EQ(outcome.kind, library::PackageOutcome::Kind::older);
    EXPECT_EQ(outcome.reason, "Version 0.9 is older than 1.0, which is installed. Install it anyway?");
    EXPECT_EQ(member.now(), member.before);
    options.older_confirmed = true;
    outcome = library::install_package(member.library(), older, options);
    EXPECT_EQ(outcome.kind, library::PackageOutcome::Kind::installed);
    EXPECT_EQ(library::installed_version(member.library(), "demo"), "0.9");
}

// The system's check: a P-256 key and a DER signature taken apart as Windows needs them; the fixtures' signatures pass.
TEST(library_package, the_system_checks_the_signature) {
    const auto key = key_of(fixture("test.key"));
    ASSERT_TRUE(key);
    ASSERT_TRUE(package_signature::point_of(*key));
    EXPECT_EQ(package_signature::point_of(*key)->size(), 65u);
    EXPECT_FALSE(package_signature::point_of(key->substr(1)));
    // r with a leading zero, s short: both become 32 bytes.
    const std::string der("\x30\x0a\x02\x03\x00\x80\x01\x02\x03\x01\x02\x03", 12);
    const auto raw = package_signature::raw_of(der);
    ASSERT_TRUE(raw);
    EXPECT_EQ(*raw, std::string(30, '\0') + "\x80\x01" + std::string(29, '\0') + "\x01\x02\x03");
    EXPECT_FALSE(package_signature::raw_of(der.substr(0, 11)));
    const auto package = fixture("demo-1.0.hcpackage");
    const auto line = package.rfind("\nHackCAD signature 1 test ");
    std::string hex = package.substr(line + 26);
    hex.pop_back();
    std::string signature;
    for (std::size_t at = 0; at < hex.size(); at += 2)
        signature += static_cast<char>(std::stoi(hex.substr(at, 2), nullptr, 16));
    EXPECT_EQ(package_signature::verify(*key, package.substr(0, line), signature), std::optional<bool>(true));
    EXPECT_EQ(package_signature::verify(*key, package.substr(0, line - 1), signature), std::optional<bool>(false));
}
