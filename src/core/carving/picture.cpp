#include "core/carving/picture.h"

#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace core::carving {

Refusal incomplete_picture() { return {"The picture is incomplete: the file ends too early."}; }
Refusal damaged_picture() { return {"The picture is damaged. Save it again as a PNG picture."}; }
Refusal stopped_picture() { return {""}; }

std::string_view after_zlib_head(std::string_view bytes) {
    if (bytes.size() < 2)
        return {};
    const unsigned first = static_cast<unsigned char>(bytes[0]), second = static_cast<unsigned char>(bytes[1]);
    const bool known = (first & 15) == 8 && (first >> 4) <= 7 && (first * 256 + second) % 31 == 0 && !(second & 32);
    return known ? bytes.substr(2) : std::string_view{};
}

// trace: R-CAM-031.C1, C2, C3, C10
std::variant<Depths, Refusal> read_picture(std::string bytes, const Progress &progress) {
    const std::string_view head = bytes;
    if (head.empty())
        return Refusal{"The file is empty."};
    if (head.starts_with(PNG_HEAD))
        return read_png(std::move(bytes), progress);
    if (PNG_HEAD.starts_with(head.substr(0, PNG_HEAD.size())))
        return incomplete_picture();
    if (head.starts_with(std::string_view("II*\0", 4)) || head.starts_with(std::string_view("MM\0*", 4)))
        return read_tiff(head, progress);
    if (head.starts_with("\xFF\xD8\xFF"))
        return Refusal{"HackCAD cannot read JPEG pictures on this computer. Save it as a PNG picture."};
    return Refusal{"HackCAD can read PNG, JPEG and TIFF pictures. This file is none of them, whatever its name says."};
}

} // namespace core::carving
