#include "core/electronics/linked_paths.h"

#include "core/disk.h"
#include "core/electronics/layout.h"
#include "core/electronics/linked.h"

#include <filesystem>
#include <memory>
#include <string>
#include <system_error>
#include <utility>

namespace core::electronics {
namespace {

namespace fs = std::filesystem;

/** The folder of a project file; empty when it has none yet. */
fs::path folder_of(const std::string &project) {
    std::error_code problem;
    const auto whole = project.empty() ? fs::path() : fs::absolute(disk::native(project), problem);
    return problem ? fs::path() : whole.lexically_normal().parent_path();
}

Model with_paths(Model model, const std::string &project, std::string (*change)(const std::string &, const std::string &)) {
    for (auto &layout : model.layouts) {
        const auto &link = layout->board.link;
        if (!link)
            continue;
        auto path = change(link->path, project);
        if (path == link->path)
            continue;
        auto moved = *link;
        moved.path = std::move(path);
        auto changed = *layout;
        changed.board.link = std::make_shared<const Linked>(std::move(moved));
        layout = std::make_shared<const Layout>(std::move(changed));
    }
    return model;
}

} // namespace

std::string near_path(const std::string &path, const std::string &project) {
    const auto folder = folder_of(project), file = disk::native(path).lexically_normal();
    if (folder.empty() || !file.is_absolute() || file.root_name() != folder.root_name())
        return path;
    const auto first = [](const fs::path &one) { return one.relative_path().empty() ? fs::path() : *one.relative_path().begin(); };
    if (first(folder) != first(file))
        return path;
    const auto shorter = file.lexically_relative(folder).generic_u8string();
    return shorter.empty() ? path : std::string(shorter.begin(), shorter.end());
}

std::string whole_path(const std::string &path, const std::string &project) {
    const auto folder = folder_of(project), file = disk::native(path);
    return folder.empty() || path.empty() || file.has_root_directory() ? path : disk::utf8((folder / file).lexically_normal().make_preferred());
}

Model with_near_paths(Model model, const std::string &project) { return with_paths(std::move(model), project, &near_path); }
Model with_whole_paths(Model model, const std::string &project) { return with_paths(std::move(model), project, &whole_path); }

} // namespace core::electronics
