#include "core/electronics/linked_files.h"

#include "core/disk.h"
#include "core/electronics/sexpr.h"
#include "core/electronics/step_board.h"
#include "core/exchange/import_file.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

namespace fs = std::filesystem;

/** Where the installers of KiCad put the 3D models. */
#ifdef _WIN32
constexpr std::array<std::string_view, 2> MODEL_FOLDERS{"C:/Program Files/KiCad/10.0/share/kicad/3dmodels", "C:/Program Files/KiCad/9.0/share/kicad/3dmodels"};
#elif defined(__APPLE__)
constexpr std::array<std::string_view, 1> MODEL_FOLDERS{"/Applications/KiCad/KiCad.app/Contents/SharedSupport/3dmodels"};
#else
constexpr std::array<std::string_view, 2> MODEL_FOLDERS{"/usr/share/kicad/3dmodels", "/usr/local/share/kicad/3dmodels"};
#endif

/** The ending of a name in small letters, with its dot. */
std::string ending_of(const fs::path &path) {
    auto text = disk::utf8(path.extension());
    std::ranges::transform(text, text.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return text;
}

bool is_step(const std::string &ending) { return ending == ".step" || ending == ".stp"; }

/** Whether a path lies in a folder; both without `..`. */
bool lies_in(const fs::path &path, const fs::path &folder) {
    const auto [end, rest] = std::ranges::mismatch(folder, path);
    return end == folder.end() && rest != path.end();
}

/** A folder by its real place, without links; empty when it is not there. */
fs::path real(const fs::path &folder) {
    std::error_code problem;
    auto found = fs::canonical(folder, problem);
    return problem ? fs::path() : found;
}

/** Whether a variable is one of KiCad's for its 3D models, such as `KICAD10_3DMODEL_DIR`, or `KISYS3DMOD` up to KiCad 5. */
bool is_for_models(std::string_view name) { return name == "KISYS3DMOD" || (name.starts_with("KICAD") && name.ends_with("_3DMODEL_DIR")); }

class Finder {
  public:
    Finder(const std::string &board_path, Variable variable) : beside_(real(disk::native(board_path).parent_path())), variable_(std::move(variable)) {}

    std::variant<std::string, Refusal> operator()(const std::string &path) {
        if (path.find("embed://") != std::string::npos)
            return Refusal{"model_embedded"};
        std::vector<fs::path> folders{beside_};
        std::string rest = path;
        if (const auto end = path.find('}'); path.starts_with("${") && end != std::string::npos) {
            const auto name = path.substr(2, end - 2);
            rest = path.substr(end + 1);
            rest.erase(0, std::min(rest.find_first_not_of("/\\"), rest.size()));
            if (is_for_models(name))
                folders = model_folders(name);
            else if (name != "KIPRJMOD")
                return Refusal{"model_outside"};
        }
        std::ranges::replace(rest, '\\', '/');
        std::string problem = "model_missing";
        for (const auto &folder : folders) {
            auto found = in(folder, disk::native(rest));
            if (std::holds_alternative<std::string>(found))
                return found;
            if (const auto &reason = std::get<Refusal>(found).reason; reason != "model_missing")
                problem = reason;
        }
        return Refusal{problem};
    }

  private:
    std::vector<fs::path> model_folders(const std::string &name) const {
        std::vector<fs::path> folders;
        if (const auto set = variable_ ? variable_(name) : std::nullopt; set && !set->empty())
            folders.push_back(real(disk::native(*set)));
        for (const auto known : MODEL_FOLDERS)
            folders.push_back(real(fs::path(known)));
        std::erase(folders, fs::path());
        return folders;
    }

    /** The bytes of a model in a folder. Nothing outside it is asked for, not even whether it is there. */
    std::variant<std::string, Refusal> in(const fs::path &folder, const fs::path &name) {
        const auto wanted = (folder / name).lexically_normal(); // an absolute name takes the place of the folder
        if (folder.empty() || !lies_in(wanted, folder))
            return Refusal{"model_outside"};
        std::vector<fs::path> names{wanted};
        if (!is_step(ending_of(wanted))) { // KiCad keeps a STEP file beside each of its pictures for the screen
            names.clear();
            for (const auto *other : {".step", ".stp", ".STEP"})
                names.push_back(fs::path(wanted).replace_extension(other));
        }
        for (const auto &one : names) {
            const auto there = real(one);
            std::error_code problem;
            if (there.empty() || !fs::is_regular_file(there, problem))
                continue;
            if (!lies_in(there, folder))
                return Refusal{"model_outside"};
            const auto size = fs::file_size(there, problem);
            if (problem || size > MOST_MODEL_BYTES || (bytes_ += std::size_t(size)) > MOST_BYTES_OF_MODELS)
                return Refusal{"model_large"};
            auto read = disk::read(disk::utf8(there));
            return std::holds_alternative<std::string>(read) ? std::move(read) : Refusal{"model_missing"};
        }
        std::error_code problem;
        return Refusal{!is_step(ending_of(wanted)) && fs::exists(wanted, problem) ? "model_format" : "model_missing"};
    }

    fs::path beside_;
    Variable variable_;
    std::size_t bytes_ = 0;
};

} // namespace

std::optional<std::string> environment(const std::string &name) {
#ifdef _WIN32
    char *text = nullptr;
    std::size_t size = 0;
    if (_dupenv_s(&text, &size, name.c_str()) != 0 || !text)
        return std::nullopt;
    const std::unique_ptr<char, decltype(&std::free)> owned(text, &std::free);
    return std::string(text);
#else
    const char *text = std::getenv(name.c_str());
    return text ? std::optional<std::string>(text) : std::nullopt;
#endif
}

FindModel models_of(const std::string &board_path, const Variable &variable) {
    return [finder = std::make_shared<Finder>(board_path, variable)](const std::string &path) { return (*finder)(path); };
}

std::variant<BoardRead, Refusal> read_board_file(const std::string &path, const kernel::Watch &watch) {
    const auto file = disk::native(path);
    const auto ending = ending_of(file);
    const bool is_kicad = ending == ".kicad_pcb";
    if (!is_kicad && !is_step(ending))
        return Refusal{"HackCAD links boards from .kicad_pcb and .step files."};
    std::error_code problem;
    if (!fs::is_regular_file(file, problem))
        return Refusal{"It is not a file."};
    const auto size = fs::file_size(file, problem);
    if (problem || size > (is_kicad ? sexpr::MOST_BYTES : exchange::MOST_BYTES))
        return Refusal{is_kicad ? "It is larger than 100 MB." : "It is larger than 1 GB."};
    auto bytes = disk::read(path);
    if (auto *refused = std::get_if<Refusal>(&bytes))
        return std::move(*refused);
    const auto name = disk::utf8(file.filename());
    if (is_kicad)
        return read_kicad(name, std::get<std::string>(std::move(bytes)), models_of(path), watch);
    return read_step_board(name, std::get<std::string>(bytes), watch);
}

} // namespace core::electronics
