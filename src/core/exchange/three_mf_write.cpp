// The 3MF archive of R-XCH-004 and R-XCH-005: the model, the paint of each slicer and its settings beside the model.
#include "core/exchange/three_mf_write.h"

#include "core/zip.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace core::exchange {
namespace {

constexpr std::string_view HEAD = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
constexpr std::string_view MODEL_PATH = "3D/3dmodel.model";
/** The ID of the list of colours; the objects come after it. */
constexpr int MATERIALS_ID = 1;

/** Text as an attribute or the content of an element may hold it. */
std::string escaped(std::string_view text) {
    std::string result;
    result.reserve(text.size());
    for (const char c : text)
        switch (c) {
        case '&': result += "&amp;"; break;
        case '<': result += "&lt;"; break;
        case '>': result += "&gt;"; break;
        case '"': result += "&quot;"; break;
        case '\'': result += "&apos;"; break;
        default: result += c;
        }
    return result;
}

/** The shortest digits that read back as the same number, without the sign of a zero. */
template <typename Number> std::string digits(Number number) {
    if (number == 0 || !std::isfinite(number))
        return "0";
    std::array<char, 32> text{};
    const auto end = std::to_chars(text.data(), text.data() + text.size(), number);
    return {text.data(), end.ptr};
}

std::string attribute(std::string_view name, std::string_view value) { return " " + std::string(name) + "=\"" + escaped(value) + "\""; }

/** A colour as 3MF has it, `#RRGGBBAA`; white when it is not `#RRGGBB`. */
std::string display_colour(const std::string &colour) {
    const bool good = colour.size() == 7 && colour[0] == '#' &&
                      colour.find_first_not_of("0123456789abcdefABCDEF", 1) == std::string::npos;
    std::string result = good ? colour : "#FFFFFF";
    for (auto &c : result)
        if (c >= 'a' && c <= 'f')
            c = static_cast<char>(c - 'a' + 'A');
    return result + "FF";
}

/** The slots that the file uses, in order: each body's and each face's. */
std::vector<int> slots_used(const ThreeMf &file) {
    std::set<int> used;
    for (const auto &body : file.bodies) {
        used.insert(body.slot);
        for (const auto &[face, slot] : body.face_slots)
            used.insert(slot);
    }
    return {used.begin(), used.end()};
}

std::size_t index_of(const std::vector<int> &slots, int slot) {
    std::size_t i = 0;
    while (i < slots.size() && slots[i] != slot)
        ++i;
    return i;
}

int object_id(std::size_t body) { return MATERIALS_ID + 1 + static_cast<int>(body); }

/** What the plate of an item adds to where it lies: Bambu Studio has all plates in one space. */
Transform on_its_plate(const ThreeMf &file, const ItemIn3mf &item, int plates) {
    auto at = item.at;
    if (file.slicer == Slicer::bambu) {
        const auto [x, y] = bambu_plate_at(item.plate, plates, file.bed_x, file.bed_y);
        at[9] += x;
        at[10] += y;
    }
    return at;
}

int plate_count(const ThreeMf &file) {
    int plates = 1;
    for (const auto &item : file.items)
        plates = std::max(plates, item.plate);
    return plates;
}

void add_object(std::string &xml, const ThreeMf &file, std::size_t number, const std::vector<int> &slots) {
    const auto &body = file.bodies[number];
    const auto paint = file.slicer == Slicer::bambu ? std::string_view("paint_color") : std::string_view("slic3rpe:mmu_segmentation");
    xml += "  <object" + attribute("id", std::to_string(object_id(number))) + attribute("name", body.name) + " type=\"model\"" +
           attribute("pid", std::to_string(MATERIALS_ID)) + attribute("pindex", std::to_string(index_of(slots, body.slot))) +
           ">\n   <mesh>\n    <vertices>\n";
    const auto &facets = *body.facets;
    for (const auto &p : facets.points)
        xml += "     <vertex x=\"" + digits(p[0]) + "\" y=\"" + digits(p[1]) + "\" z=\"" + digits(p[2]) + "\"/>\n";
    xml += "    </vertices>\n    <triangles>\n";
    for (std::size_t t = 0; t < facets.triangles.size(); ++t) {
        const auto &[a, b, c] = facets.triangles[t];
        xml += "     <triangle v1=\"" + std::to_string(a) + "\" v2=\"" + std::to_string(b) + "\" v3=\"" + std::to_string(c) + "\"";
        const auto own = t < facets.faces.size() ? body.face_slots.find(facets.faces[t]) : body.face_slots.end();
        if (own != body.face_slots.end() && own->second != body.slot) { // the standard colour and the slicer's slot (C3, C5)
            xml += attribute("p1", std::to_string(index_of(slots, own->second)));
            if (own->second <= MOST_PAINTED)
                xml += attribute(paint, painted(own->second));
        }
        xml += "/>\n";
    }
    xml += "    </triangles>\n   </mesh>\n  </object>\n";
}

std::string model_xml(const ThreeMf &file) {
    const auto slots = slots_used(file);
    const bool bambu = file.slicer == Slicer::bambu;
    std::string xml(HEAD);
    xml += "<model unit=\"millimeter\" xml:lang=\"en-US\" xmlns=\"http://schemas.microsoft.com/3dmanufacturing/core/2015/02\"";
    xml += bambu ? " xmlns:BambuStudio=\"http://schemas.bambulab.com/package/2021\">\n"
                 : " xmlns:slic3rpe=\"http://schemas.slic3r.org/3mf/2017/06\">\n";
    const auto metadata = [&](std::string_view name, std::string_view value) {
        xml += " <metadata" + attribute("name", name) + ">" + escaped(value) + "</metadata>\n";
    };
    metadata("Title", file.title);
    metadata("Application", file.application);
    if (bambu) {
        metadata("BambuStudio:3mfVersion", "1");
    } else {
        metadata("slic3rpe:Version3mf", "1");
        metadata("slic3rpe:MmPaintingVersion", "1");
    }
    xml += " <resources>\n  <basematerials" + attribute("id", std::to_string(MATERIALS_ID)) + ">\n";
    for (const int slot : slots) {
        const auto held = file.slots.find(slot);
        const auto material = held == file.slots.end() ? std::string("PLA") : held->second.material;
        xml += "   <base" + attribute("name", "Slot " + std::to_string(slot) + " " + material) +
               attribute("displaycolor", display_colour(held == file.slots.end() ? std::string() : held->second.colour)) + "/>\n";
    }
    xml += "  </basematerials>\n";
    for (std::size_t body = 0; body < file.bodies.size(); ++body)
        add_object(xml, file, body, slots);
    xml += " </resources>\n <build>\n";
    const int plates = plate_count(file);
    for (const auto &item : file.items) {
        std::string transform;
        for (const double number : on_its_plate(file, item, plates))
            transform += (transform.empty() ? "" : " ") + digits(number);
        xml += "  <item" + attribute("objectid", std::to_string(object_id(item.body))) + attribute("transform", transform) +
               " printable=\"1\"/>\n";
    }
    xml += " </build>\n</model>\n";
    return xml;
}

/** How many copies of each body the file has. */
std::vector<int> copies(const ThreeMf &file) {
    std::vector<int> result(file.bodies.size());
    for (const auto &item : file.items)
        ++result[item.body];
    return result;
}

/** The slot of each object as PrusaSlicer reads it. */
std::string prusa_config(const ThreeMf &file) {
    std::string xml(HEAD);
    xml += "<config>\n";
    const auto count = copies(file);
    for (std::size_t body = 0; body < file.bodies.size(); ++body) {
        const auto &one = file.bodies[body];
        const auto id = std::to_string(object_id(body));
        const auto last = std::to_string(one.facets->triangles.empty() ? 0 : one.facets->triangles.size() - 1);
        xml += " <object" + attribute("id", id) + attribute("instances_count", std::to_string(count[body])) + ">\n";
        xml += "  <metadata type=\"object\" key=\"name\"" + attribute("value", one.name) + "/>\n";
        xml += "  <metadata type=\"object\" key=\"extruder\"" + attribute("value", std::to_string(one.slot)) + "/>\n";
        xml += "  <volume firstid=\"0\"" + attribute("lastid", last) + ">\n";
        xml += "   <metadata type=\"volume\" key=\"name\"" + attribute("value", one.name) + "/>\n";
        xml += "   <metadata type=\"volume\" key=\"volume_type\" value=\"ModelPart\"/>\n  </volume>\n </object>\n";
    }
    xml += "</config>\n";
    return xml;
}

/** The slot of each object and the plates, as Bambu Studio reads them. */
std::string bambu_config(const ThreeMf &file) {
    std::string xml(HEAD);
    xml += "<config>\n";
    const auto key = [&](std::string_view indent, std::string_view name, const std::string &value) {
        xml += std::string(indent) + "<metadata" + attribute("key", name) + attribute("value", value) + "/>\n";
    };
    for (std::size_t body = 0; body < file.bodies.size(); ++body) {
        const auto &one = file.bodies[body];
        const auto id = std::to_string(object_id(body));
        xml += "  <object" + attribute("id", id) + ">\n";
        key("    ", "name", one.name);
        key("    ", "extruder", std::to_string(one.slot));
        xml += "    <part" + attribute("id", id) + " subtype=\"normal_part\">\n";
        key("      ", "name", one.name);
        key("      ", "matrix", "1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1");
        xml += "    </part>\n  </object>\n";
    }
    for (int plate = 1; plate <= plate_count(file); ++plate) {
        xml += "  <plate>\n";
        key("    ", "plater_id", std::to_string(plate));
        key("    ", "plater_name", "");
        key("    ", "locked", "false");
        std::vector<int> instance(file.bodies.size());
        for (const auto &item : file.items) {
            const int number = instance[item.body]++;
            if (item.plate != plate)
                continue;
            xml += "    <model_instance>\n";
            key("      ", "object_id", std::to_string(object_id(item.body)));
            key("      ", "instance_id", std::to_string(number));
            xml += "    </model_instance>\n";
        }
        xml += "  </plate>\n";
    }
    xml += "</config>\n";
    return xml;
}

} // namespace

std::optional<Slicer> slicer_named(std::string_view id) {
    if (id == "bambustudio")
        return Slicer::bambu;
    if (id == "prusaslicer")
        return Slicer::prusa;
    return {};
}

std::string painted(int slot) {
    constexpr std::string_view HEX = "0123456789ABCDEF";
    if (slot < 1 || slot > MOST_PAINTED)
        return {};
    if (slot < 3) // two bits that say the triangle is whole, two for its slot
        return std::string(1, HEX[static_cast<std::size_t>(slot) << 2]);
    return std::string(1, HEX[static_cast<std::size_t>(slot - 3)]) + "C"; // `11` and four bits more, the last digit first
}

std::array<double, 2> bambu_plate_at(int plate, int plates, double bed_x, double bed_y) {
    const double root = std::sqrt(static_cast<double>(std::max(plates, 1)));
    const double rounded = std::round(root);
    const int columns = static_cast<int>(root > rounded ? rounded + 1 : rounded);
    const int index = std::max(plate, 1) - 1;
    constexpr double GAP = 1.0 + 1.0 / 5;
    return {(index % columns) * bed_x * GAP, -(index / columns) * bed_y * GAP};
}

std::string write_3mf(const ThreeMf &file) {
    std::vector<zip::Entry> entries;
    entries.push_back(zip::pack("[Content_Types].xml", std::string(HEAD) +
                                                           "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">\n"
                                                           " <Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>\n"
                                                           " <Default Extension=\"model\" ContentType=\"application/vnd.ms-package.3dmanufacturing-3dmodel+xml\"/>\n"
                                                           " <Default Extension=\"config\" ContentType=\"application/xml\"/>\n"
                                                           "</Types>\n"));
    entries.push_back(zip::pack("_rels/.rels", std::string(HEAD) +
                                                   "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">\n"
                                                   " <Relationship Target=\"/" + std::string(MODEL_PATH) +
                                                   "\" Id=\"rel0\" Type=\"http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel\"/>\n"
                                                   "</Relationships>\n"));
    entries.push_back(zip::pack(std::string(MODEL_PATH), model_xml(file)));
    if (file.slicer == Slicer::bambu)
        entries.push_back(zip::pack("Metadata/model_settings.config", bambu_config(file)));
    else
        entries.push_back(zip::pack("Metadata/Slic3r_PE_model.config", prusa_config(file)));
    return zip::write(entries);
}

} // namespace core::exchange
