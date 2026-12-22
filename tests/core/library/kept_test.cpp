// The copies of library parts that a project keeps (R-LIB-001 C6, R-APP-004 C3, A-LIB-1 K2).
#include "library_work.h"

#include "../temporary.h"

#include "core/files.h"
#include "core/zip.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

using namespace library_work;

namespace {

// A part of a library folder: the built-in socket head cap screw with another ID and a version.
std::string screw_file(const std::string &version, const std::string &length) {
    return changed(builtin("socket-head-cap-screw-metric"), [&](json::Value &file) {
        at(file, "id") = {std::string("shop-screw")};
        at(file, "version") = {version};
        for (auto &row : std::get<json::Array>(at(file, "sizes").content))
            if (*at(row, "name").as<std::string>() == "M3 × 10")
                at(at(row, "values"), "length") = {length};
    });
}

// The part of a library folder, read from it.
library::Part from_folder(const Temporary &folder) {
    const auto library = library::load_library(folder.path(""), "");
    const auto *part = library::find_part(library, "shop-screw");
    if (!part)
        throw std::runtime_error("shop-screw not read");
    return *part;
}

core::Model opened(const std::string &path) {
    auto project = core::open(path);
    if (!std::holds_alternative<core::Project>(project))
        throw std::runtime_error("not opened");
    return std::get<core::Project>(std::move(project)).model;
}

// The names of the entries of a project file in `library/` that hold a part.
std::vector<std::string> templates(const std::string &path) {
    std::vector<std::string> names;
    const auto archive = zip::read(bytes_of(path));
    for (const auto &entry : std::get<std::vector<zip::Entry>>(archive))
        if (entry.name.starts_with("library/") && entry.name != "library/")
            names.push_back(entry.name);
    return names;
}

} // namespace

// R-APP-004 TC-2: a project that uses a part of a library folder opens with it after the folder is gone, the same shape.
TEST(library_kept, a_project_opens_without_its_library_folder) {
    Temporary library, projects;
    std::filesystem::create_directories(library.folder() / "library");
    put(library.path("library/shop-screw.json"), screw_file("1.0.0", "10 mm"));
    const auto part = from_folder(library);
    const auto volume = measures(solid(part, "M3 × 10")).volume;

    core::Model model;
    library::keep(model, part);
    library::keep(model, part); // used twice: one copy
    const auto path = projects.path("bracket.hackcad");
    ASSERT_FALSE(core::save(core::pack(model, nullptr), path, disk::real()));
    std::filesystem::remove_all(library.folder());

    const auto again = library::kept(opened(path));
    EXPECT_TRUE(again.faulty.empty());
    ASSERT_EQ(again.parts.size(), 1u);
    EXPECT_EQ(again.parts[0].origin, library::Origin::project);
    EXPECT_NEAR(measures(solid(again.parts[0], "M3 × 10")).volume, volume, 1e-6);
    EXPECT_EQ(templates(path), std::vector<std::string>{"library/shop-screw.json"});
}

// R-LIB-001 TC-3 (C6): a new version in the library changes nothing in a project that keeps the old one, nor does its loss.
TEST(library_kept, a_project_keeps_the_version_it_used) {
    Temporary library, projects;
    std::filesystem::create_directories(library.folder() / "library");
    put(library.path("library/shop-screw.json"), screw_file("1.0.0", "10 mm"));
    core::Model model;
    library::keep(model, from_folder(library));
    const auto path = projects.path("bracket.hackcad");
    ASSERT_FALSE(core::save(core::pack(model, nullptr), path, disk::real()));

    put(library.path("library/shop-screw.json"), screw_file("2.0.0", "12 mm"));
    EXPECT_EQ(from_folder(library).version, "2.0.0");
    auto reopened = opened(path);
    auto kept = library::kept(reopened);
    ASSERT_EQ(kept.parts.size(), 1u);
    EXPECT_EQ(kept.parts[0].version, "1.0.0");
    EXPECT_NEAR(measures(solid(kept.parts[0], "M3 × 10")).low.z, -10, 0.01);

    std::filesystem::remove_all(library.folder());
    // Saved again without a change, the copy is still the one it was.
    ASSERT_FALSE(core::save(core::pack(reopened, nullptr), path, disk::real()));
    kept = library::kept(opened(path));
    ASSERT_EQ(kept.parts.size(), 1u);
    EXPECT_EQ(kept.parts[0].version, "1.0.0");
    EXPECT_TRUE(kept.faulty.empty());

    // Kept by the project, a copy of another version replaces the old one.
    const auto newer = library::read_part(screw_file("2.0.0", "12 mm"));
    ASSERT_TRUE(std::holds_alternative<library::Part>(newer));
    library::keep(reopened, std::get<library::Part>(newer));
    EXPECT_EQ(library::kept(reopened).parts.at(0).version, "2.0.0");
}

// A copy that cannot be read is named with its reason, and stays in the file as it was.
TEST(library_kept, a_damaged_copy_is_named) {
    core::Model model;
    model.library.emplace("broken", std::make_shared<const std::string>("{\"format\": 1}"));
    const auto kept = library::kept(model);
    EXPECT_TRUE(kept.parts.empty());
    ASSERT_EQ(kept.faulty.size(), 1u);
    EXPECT_EQ(kept.faulty[0].file, "library/broken.json");
    EXPECT_EQ(kept.faulty[0].reason, "The part has no \"id\".");
}
