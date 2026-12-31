// The files of a job on the disk: all of them or none (R-CAM-024 C20).
#include "core/cam/post_files.h"

#include "core/disk.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include <gtest/gtest.h>

using namespace core;
using State = cam::Saving::State;

namespace {

/** A disk that takes only some bytes. */
struct Small : disk::Disk {
    std::size_t room = 0;
    std::error_code write(std::FILE *file, std::string_view bytes) override {
        if (bytes.size() > room)
            return std::make_error_code(std::errc::no_space_on_device);
        room -= bytes.size();
        return Disk::write(file, bytes);
    }
};

struct Saves : testing::Test {
    std::filesystem::path folder = std::filesystem::temp_directory_path() / ("hackcad-post-" + disk::unique_name());
    std::vector<cam::NamedText> files{{"box_A.nc", "( first )\nM2\n"}, {"box_B.nc", "( second )\nM2\n"}};
    static constexpr std::size_t STEM = 3;

    void SetUp() override { std::filesystem::create_directories(folder); }
    void TearDown() override {
        std::error_code ignored;
        std::filesystem::permissions(folder, std::filesystem::perms::owner_all, ignored);
        std::filesystem::remove_all(folder, ignored);
    }
    /** Everything in the folder, with what is in it. */
    std::map<std::string, std::string> all() const {
        std::map<std::string, std::string> result;
        for (const auto &one : std::filesystem::directory_iterator(folder)) {
            std::ifstream file(one.path(), std::ios::binary);
            std::stringstream text;
            text << file.rdbuf();
            result[one.path().filename().string()] = text.str();
        }
        return result;
    }
    cam::Saving save(cam::Existing existing = cam::Existing::ask, disk::Disk &disk = disk::real()) const { return cam::save_files(folder.string(), files, STEM, existing, disk); }
};

} // namespace

TEST_F(Saves, all_files_as_they_were_checked) {
    const auto saved = save();
    EXPECT_EQ(saved.state, State::saved) << saved.problem;
    EXPECT_EQ(saved.names, (std::vector<std::string>{"box_A.nc", "box_B.nc"}));
    EXPECT_EQ(all(), (std::map<std::string, std::string>{{"box_A.nc", files[0].text}, {"box_B.nc", files[1].text}}));
}

// trace: R-CAM-024/TC-8
TEST_F(Saves, a_disk_that_fills_up_leaves_none_of_them) {
    for (const std::size_t room : {std::size_t{0}, files[0].text.size(), files[0].text.size() + files[1].text.size() - 1}) {
        Small disk;
        disk.room = room;
        const auto saved = save(cam::Existing::ask, disk);
        EXPECT_EQ(saved.state, State::failed);
        EXPECT_NE(saved.problem.find("full"), std::string::npos) << saved.problem;
        EXPECT_TRUE(saved.names.empty());
        EXPECT_TRUE(all().empty()) << room;
    }
}

// trace: R-CAM-024/TC-8
TEST_F(Saves, a_file_that_is_there_stays_until_somebody_says_so) {
    std::ofstream(folder / "box_B.nc") << "mine";
    const std::map<std::string, std::string> before{{"box_B.nc", "mine"}};
    const auto asked = save();
    EXPECT_EQ(asked.state, State::exists);
    EXPECT_EQ(asked.existing, std::vector<std::string>{"box_B.nc"});
    EXPECT_EQ(all(), before);

    // Not enough room for both: the old one is still there afterwards.
    Small disk;
    disk.room = files[0].text.size() + 2;
    EXPECT_EQ(save(cam::Existing::replace, disk).state, State::failed);
    EXPECT_EQ(all(), before);

    const auto renamed = save(cam::Existing::rename);
    EXPECT_EQ(renamed.state, State::saved);
    EXPECT_EQ(renamed.names, (std::vector<std::string>{"box-2_A.nc", "box-2_B.nc"}));
    EXPECT_EQ(all().size(), 3U);
    EXPECT_EQ(all().at("box_B.nc"), "mine");

    EXPECT_EQ(save(cam::Existing::replace).state, State::saved);
    EXPECT_EQ(all().at("box_B.nc"), files[1].text);
    EXPECT_EQ(all().size(), 4U);
}

/** One of them would take the place of the other, on many disks also when only capital letters differ. */
// trace: R-CAM-024.C24
TEST_F(Saves, two_files_of_one_name_are_not_saved) {
    for (const std::string name : {"box_A.nc", "box_a.NC"})
        for (const auto existing : {cam::Existing::ask, cam::Existing::replace, cam::Existing::rename}) {
            files[1].name = name;
            const auto refused = save(existing);
            EXPECT_EQ(refused.state, State::failed);
            EXPECT_EQ(refused.problem, "Nothing was saved: two files would have the same name, " + name + ".");
            EXPECT_TRUE(all().empty());
        }
}

TEST_F(Saves, a_folder_that_is_not_there_or_is_closed_is_named_as_the_reason) {
    const auto gone = cam::save_files((folder / "nowhere").string(), files, STEM, cam::Existing::ask, disk::real());
    EXPECT_EQ(gone.state, State::failed);
    EXPECT_FALSE(gone.problem.empty());
    EXPECT_EQ(cam::save_files("", files, STEM, cam::Existing::ask, disk::real()).state, State::failed);
#ifndef _WIN32
    std::filesystem::permissions(folder, std::filesystem::perms::owner_read | std::filesystem::perms::owner_exec);
    const auto closed = save();
    EXPECT_EQ(closed.state, State::failed);
    EXPECT_FALSE(closed.problem.empty());
    std::filesystem::permissions(folder, std::filesystem::perms::owner_all);
    EXPECT_TRUE(all().empty());
#endif
}

TEST_F(Saves, a_folder_with_a_file_of_every_name_gets_the_next_free_one) {
    for (const std::string name : {"box_A.nc", "box-2_B.nc", "box-3_A.nc"})
        std::ofstream(folder / name) << "mine";
    const auto saved = save(cam::Existing::rename);
    EXPECT_EQ(saved.names, (std::vector<std::string>{"box-4_A.nc", "box-4_B.nc"})) << saved.problem;
}
