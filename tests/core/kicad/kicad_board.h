// Boards as KiCad would save them, written out by hand for the tests: no file of KiCad itself and nothing from its libraries. The words
// are those of https://dev-docs.kicad.org/en/file-formats/sexpr-pcb/ (checked 2026-12-31). Places are as in the file, with y down.
#pragma once

#include <cstddef>
#include <cstdio>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace kicad_board {

inline std::string shown(double value) {
    char text[40];
    std::snprintf(text, sizeof text, "%.6f", value);
    std::string number = text;
    number.erase(number.find_last_not_of('0') + 1);
    if (number.ends_with('.'))
        number.pop_back();
    return number == "-0" ? "0" : number;
}
inline std::string pair(double x, double y) { return shown(x) + " " + shown(y); }

struct Pad {
    std::string number;
    double x, y, width, height;
    std::string shape = "roundrect";
    double drill = 0, slot = 0; // a slot is `slot` high
};

struct Part {
    std::string name, footprint, value;
    double x, y, angle;
    bool back;
    std::vector<Pad> pads;
    double reach_x, reach_y; // half of its courtyard
    std::string model = {};
    std::string more = {};
};

struct Hole {
    std::string name;
    double x, y, drill;
};

struct Track {
    std::string net;
    double x1, y1, x2, y2;
    bool back;
};

struct Board {
    int major = 10;
    std::string version = {}; // another number than that of `major`
    std::vector<std::string> edges;
    std::vector<Part> parts;
    std::vector<Hole> holes;
    std::map<std::string, std::string> nets; // by pin, such as U1.3
    std::vector<Track> tracks;
    std::vector<std::string> more;
    int copper = 2;

    Part &part(std::string_view name) {
        for (auto &one : parts)
            if (one.name == name)
                return one;
        return parts.at(parts.size());
    }

    // KiCad 9 numbers its nets and 10 only names them.
    std::string net(const std::string &name, bool with_name) const {
        if (major >= 10)
            return "(net \"" + name + "\")";
        int number = 1;
        for (const auto &one : names()) {
            if (one == name)
                break;
            ++number;
        }
        return "(net " + std::to_string(number) + (with_name ? " \"" + name + "\"" : "") + ")";
    }
    std::vector<std::string> names() const {
        std::map<std::string, int> all;
        for (const auto &[pin, name] : nets)
            all.emplace(name, 0);
        std::vector<std::string> list;
        for (const auto &[name, unused] : all)
            list.push_back(name);
        return list;
    }

    std::string text() const {
        const auto number = !version.empty() ? version : major == 10 ? "20260206" : major == 9 ? "20241229" : major == 8 ? "20240108" : "20221018";
        std::string out = "(kicad_pcb\n\t(version " + number + ")\n\t(generator \"pcbnew\")\n\t(generator_version \"" + std::to_string(major) + ".0\")\n";
        out += "\t(general\n\t\t(thickness 1.6)\n\t\t(legacy_teardrops no)\n\t)\n\t(paper \"A4\")\n\t(layers\n\t\t(0 \"F.Cu\" signal)\n";
        for (int i = 1; i + 1 < copper; ++i)
            out += "\t\t(" + std::to_string(2 + 2 * i) + " \"In" + std::to_string(i) + ".Cu\" signal)\n";
        out += "\t\t(2 \"B.Cu\" signal)\n\t\t(5 \"F.SilkS\" user \"F.Silkscreen\")\n\t\t(25 \"Edge.Cuts\" user)\n\t\t(31 \"F.CrtYd\" user \"F.Courtyard\")\n"
               "\t\t(29 \"B.CrtYd\" user \"B.Courtyard\")\n\t\t(35 \"F.Fab\" user)\n\t)\n\t(setup\n\t\t(pad_to_mask_clearance 0)\n\t)\n";
        if (major < 10) {
            out += "\t(net 0 \"\")\n";
            int count = 0;
            for (const auto &name : names())
                out += "\t(net " + std::to_string(++count) + " \"" + name + "\")\n";
        }
        for (const auto &hole : holes)
            out += "\t(footprint \"MountingHole:MountingHole_3.2mm_M3\"\n\t\t(layer \"F.Cu\")\n\t\t(uuid \"hole-" + hole.name + "\")\n\t\t(at " + pair(hole.x, hole.y) +
                   ")\n\t\t(property \"Reference\" \"" + hole.name + "\"\n\t\t\t(at 0 -4 0)\n\t\t\t(layer \"F.SilkS\")\n\t\t)\n\t\t(pad \"\" np_thru_hole circle\n\t\t\t(at 0 0)\n\t\t\t(size " +
                   pair(hole.drill, hole.drill) + ")\n\t\t\t(drill " + shown(hole.drill) + ")\n\t\t\t(layers \"*.Cu\" \"*.Mask\")\n\t\t\t(uuid \"pad-" + hole.name + "\")\n\t\t)\n\t)\n";
        for (const auto &part : parts)
            out += text_of(part);
        for (const auto &edge : edges)
            out += "\t" + edge + "\n";
        std::size_t count = 0;
        for (const auto &track : tracks)
            out += "\t(segment\n\t\t(start " + pair(track.x1, track.y1) + ")\n\t\t(end " + pair(track.x2, track.y2) + ")\n\t\t(width 0.5)\n\t\t(layer \"" + (track.back ? "B.Cu" : "F.Cu") +
                   "\")\n\t\t" + net(track.net, false) + "\n\t\t(uuid \"track-" + std::to_string(++count) + "\")\n\t)\n";
        for (const auto &one : more)
            out += "\t" + one + "\n";
        return out + "\t(embedded_fonts no)\n)\n";
    }

    std::string text_of(const Part &part) const {
        const std::string side = part.back ? "B" : "F";
        std::string out = "\t(footprint \"" + part.footprint + "\"\n\t\t(layer \"" + side + ".Cu\")\n\t\t(uuid \"part-" + part.name + "\")\n\t\t(at " + pair(part.x, part.y) +
                          (part.angle != 0 ? " " + shown(part.angle) : "") + ")\n\t\t(property \"Reference\" \"" + part.name + "\"\n\t\t\t(at 0 -3 0)\n\t\t\t(layer \"" + side +
                          ".SilkS\")\n\t\t)\n\t\t(property \"Value\" \"" + part.value + "\"\n\t\t\t(at 0 3 0)\n\t\t\t(layer \"" + side + ".Fab\")\n\t\t)\n\t\t(attr smd)\n\t\t(fp_rect\n\t\t\t(start " +
                          pair(-part.reach_x, -part.reach_y) + ")\n\t\t\t(end " + pair(part.reach_x, part.reach_y) + ")\n\t\t\t(stroke (width 0.05) (type solid))\n\t\t\t(fill no)\n\t\t\t(layer \"" + side +
                          ".CrtYd\")\n\t\t)\n";
        for (const auto &pad : part.pads) {
            const auto pin = nets.find(part.name + "." + pad.number);
            out += "\t\t(pad \"" + pad.number + "\" " + (pad.drill > 0 ? "thru_hole " : "smd ") + pad.shape + "\n\t\t\t(at " + pair(pad.x, pad.y) + (part.angle != 0 ? " " + shown(part.angle) : "") +
                   ")\n\t\t\t(size " + pair(pad.width, pad.height) + ")\n";
            if (pad.drill > 0)
                out += pad.slot > 0 ? "\t\t\t(drill oval " + pair(pad.drill, pad.slot) + ")\n" : "\t\t\t(drill " + shown(pad.drill) + ")\n";
            out += pad.drill > 0 ? std::string("\t\t\t(layers \"*.Cu\" \"*.Mask\")\n") : "\t\t\t(layers \"" + side + ".Cu\" \"" + side + ".Mask\" \"" + side + ".Paste\")\n";
            if (pin != nets.end())
                out += "\t\t\t" + net(pin->second, true) + "\n";
            out += "\t\t\t(uuid \"pad-" + part.name + "-" + pad.number + "\")\n\t\t)\n";
        }
        out += part.more;
        if (!part.model.empty())
            out += "\t\t(model \"" + part.model + "\"\n\t\t\t(offset (xyz 0 0 0))\n\t\t\t(scale (xyz 1 1 1))\n\t\t\t(rotate (xyz 0 0 0))\n\t\t)\n";
        return out + "\t)\n";
    }
};

inline std::string line(double x1, double y1, double x2, double y2, const std::string &key) {
    return "(gr_line (start " + pair(x1, y1) + ") (end " + pair(x2, y2) + ") (stroke (width 0.1) (type default)) (layer \"Edge.Cuts\") (uuid \"" + key + "\"))";
}

inline std::vector<std::string> box(double x, double y, double width, double height) {
    return {line(x, y, x + width, y, "edge-top"), line(x + width, y + height, x + width, y, "edge-right"), line(x, y + height, x + width, y + height, "edge-bottom"), line(x, y, x, y + height, "edge-left")};
}

inline std::vector<Pad> two(double apart, double width, double height) { return {{"1", -apart / 2, 0, width, height}, {"2", apart / 2, 0, width, height}}; }

// A game controller: 220 x 88 mm with its upper left corner at 40, 30, four holes, twelve parts of which two are on the back, 22
// connections and 40 traces.
inline Board pocket_arcade(int major = 10) {
    Board board;
    board.major = major;
    board.edges = box(40, 30, 220, 88);
    board.holes = {{"H1", 46, 36, 3.2}, {"H2", 254, 36, 3.2}, {"H3", 46, 112, 3.2}, {"H4", 254, 112, 3.2}};
    std::vector<Pad> controller, driver;
    for (int i = 0; i < 5; ++i) {
        controller.push_back({std::to_string(i + 1), -8.89, -5.08 + 2.54 * i, 1.7, 1.7, i == 0 ? "rect" : "circle", 1});
        controller.push_back({std::to_string(10 - i), 8.89, -5.08 + 2.54 * i, 1.7, 1.7, "circle", 1});
    }
    for (int i = 0; i < 4; ++i) {
        driver.push_back({std::to_string(i + 1), -2.7, -1.905 + 1.27 * i, 1.5, 0.6});
        driver.push_back({std::to_string(8 - i), 2.7, -1.905 + 1.27 * i, 1.5, 0.6});
    }
    board.parts = {
        {"U1", "Project:Controller", "RP2040", 150, 74, 0, false, controller, 11, 8},
        {"U2", "Package_TO_SOT_SMD:SOT-23", "AP2112", 200, 50, 45, true, {{"1", -1, 0.95, 1, 0.6}, {"2", -1, -0.95, 1, 0.6}, {"3", 1, 0, 1, 0.6}}, 2, 1.8},
        {"U3", "Package_SO:SOIC-8", "DRV8833", 100, 60, 90, false, driver, 3.7, 2.75},
        {"J1", "Connector_USB:USB_C_Receptacle", "USB-C", 150, 33, 180, false, {{"1", -3, 2.5, 0.6, 1.2}, {"2", -1, 2.5, 0.6, 1.2}, {"3", 1, 2.5, 0.6, 1.2}, {"4", 3, 2.5, 0.6, 1.2}}, 4.5, 3.5},
        {"J2", "Connector_JST:JST_PH_2", "Battery", 90, 95, 0, false, {{"1", -1, 0, 1.2, 1.75, "oval", 0.75}, {"2", 1, 0, 1.2, 1.75, "oval", 0.75}}, 3, 2.5},
        {"R1", "Resistor_SMD:R_0805", "330", 120, 80, 0, false, two(1.825, 1.025, 1.4), 1.68, 0.95},
        {"R2", "Resistor_SMD:R_0805", "10k", 120, 90, 90, false, two(1.825, 1.025, 1.4), 1.68, 0.95},
        {"C1", "Capacitor_SMD:C_0805", "100n", 110, 52, 0, false, two(1.9, 1, 1.45), 1.7, 0.98},
        {"C2", "Capacitor_SMD:C_0805", "10u", 210, 60, 30, true, two(1.9, 1, 1.45), 1.7, 0.98},
        {"D1", "LED_THT:LED_D5.0mm", "red", 130, 85, 0, false, {{"1", 0, 0, 1.8, 1.8, "rect", 0.9}, {"2", 2.54, 0, 1.8, 1.8, "circle", 0.9}}, 4, 3.3},
        {"SW1", "Button_Switch_THT:SW_PUSH_6mm", "A", 230, 80, 0, false, {{"1", -3.25, 0, 2, 2, "circle", 1.1}, {"2", 3.25, 0, 2, 2, "circle", 1.1}}, 4.5, 3.5},
        {"SW2", "Button_Switch_THT:SW_PUSH_6mm", "B", 230, 95, 0, false, {{"1", -3.25, 0, 2, 2, "circle", 1.1}, {"2", 3.25, 0, 2, 2, "circle", 1.1}}, 4.5, 3.5},
    };
    const std::map<std::string, std::vector<std::string>> nets = {
        {"GND", {"U1.1", "U2.1", "U3.4", "J1.1", "J2.1", "R2.2", "C1.2", "C2.2", "D1.2", "SW1.2", "SW2.2"}},
        {"+3V3", {"U1.2", "U3.8", "C1.1", "R1.1", "U2.3"}},
        {"VBUS", {"J1.2", "U2.2", "C2.1"}},
        {"/Power/BAT", {"J2.2", "U3.1"}},
        {"USB_D+", {"J1.3", "U1.3"}},
        {"USB_D-", {"J1.4", "U1.4"}},
        {"LED", {"U1.5", "R2.1"}},
        {"Net-(D1-A)", {"R1.2", "D1.1"}},
        {"BTN_A", {"U1.6", "SW1.1"}},
        {"unconnected-(SW2-Pad1)", {"SW2.1"}},
    };
    for (const auto &[name, pins] : nets)
        for (const auto &pin : pins)
            board.nets.emplace(pin, name);
    for (int i = 0; i < 40; ++i)
        board.tracks.push_back({i % 2 == 0 ? "GND" : "+3V3", 50.0 + 5 * i, 110, 52.0 + 5 * i, 108, i % 4 == 3});
    board.more = {"(via (at 52 108) (size 0.8) (drill 0.4) (layers \"F.Cu\" \"B.Cu\") " + board.net("GND", false) + " (uuid \"via-1\"))"};
    return board;
}

} // namespace kicad_board
