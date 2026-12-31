// What a machine has for safety, and what gives or takes its power: an emergency stop, a motor supply, a mill, and a battery with its pocket
// (R-ELEC-035 C1, R-ELEC-036 C1). HackCAD measured none of them, so their sizes are settings and their files say that they are to be measured.
#include "recipes_modules.h"

#include <string>
#include <utility>
#include <vector>

namespace recipes {
namespace {

const std::string MEASURE_YOURS = "The sizes are HackCAD's own starting values and no maker's: measure yours and type them. ";

Value labelled(const std::string &label, const std::string &smallest, const std::string &largest) {
    return Value{Object{{"label", text(label)}, {"smallest", text(smallest)}, {"largest", text(largest)}}};
}

/** A block that begins at x = 0, where its wires leave, and is as long, wide and high as the settings say. */
void block_from_wires(Drawing &drawing) {
    drawing.block("2 * length", "width", "height");
    drawing.block_at(-500, 0, 1000, 1000, 1000, {.operation = "cut"});
}

/** An emergency stop for a hole in a panel; the seat is the front of the panel. */
File estop() {
    Drawing drawing("estop");
    drawing.setting("head", "40 mm", true);
    drawing.setting("height", "30 mm", true);
    drawing.setting("hole", "22 mm", true);
    drawing.setting("behind", "50 mm");
    drawing.setting("depth", "10 mm", true);
    drawing.disc("head", "height");
    drawing.disc("hole", "behind", {.operation = "join", .reverse = true});
    auto one = facts("estop-button", "E-stop button", "controls",
                     MEASURE_YOURS + "It has one contact that opens when the button is pressed. Buy one that stays down until it is turned or pulled, and whose contact may break the current and the voltage of "
                                     "your motor: HackCAD knows neither. What it is for: EU Machinery Directive 2006/42/EC, Annex I, 1.2.4.3, and HSE L22, paragraphs 175 to 178",
                     {"e-stop", "estop", "emergency stop", "stop", "safety", "mushroom"},
                     wired("S", "ESTOP", {{{"1", "contact", {}, power("contact")}, {-5, 0, -50}}, {{"2", "contact", {}, power("contact")}, {5, 0, -50}}}), CHECKED_SAFETY);
    one.electronic->insert_or_assign("rules", Value{Array{text("breaks_motor_power")}});
    one.exposed = {"head", "height", "hole", "depth"};
    one.settings = Object{{"head", labelled("Width of the head", "10 mm", "120 mm")},
                          {"height", labelled("Height above the panel", "5 mm", "100 mm")},
                          {"hole", labelled("Hole in the panel", "5 mm", "60 mm")},
                          {"depth", labelled("Depth of the hole", "1 mm", "60 mm")}};
    one.footprint = {fitted(cut("hole", "depth"), "slip")};
    return file(one, drawing);
}

/** What a motor gets its current from: a closed supply, or the one that came with the machine. */
File motor_supply_unit() {
    Drawing drawing("motorsupply");
    drawing.setting("length", "110 mm", true);
    drawing.setting("width", "78 mm", true);
    drawing.setting("height", "36 mm", true);
    block_from_wires(drawing);
    auto one = facts("motor-supply-dc", "Motor supply, DC", "power",
                     MEASURE_YOURS + "It stands for the supply of a motor or of its driver, whatever its voltage. Mains voltage can kill: leave that side of it to someone who knows it",
                     {"supply", "power supply", "psu", "motor", "dc", "power"},
                     wired("PS", "POWER", {{{"+", "+", "supply", power("source")}, {0, 5, 3}}, {ground("-"), {0, -5, 3}}}), CHECKED_SAFETY);
    one.exposed = {"length", "width", "height"};
    one.settings = Object{{"length", labelled("Length", "10 mm", "400 mm")}, {"width", labelled("Width", "10 mm", "400 mm")}, {"height", labelled("Height", "5 mm", "200 mm")}};
    return file(one, drawing);
}

/** The motor of a mill, with the two wires that its supply goes to. */
File mill() {
    Drawing drawing("mill");
    drawing.setting("body", "52 mm", true);
    drawing.setting("height", "150 mm", true);
    drawing.disc("body", "height");
    auto one = facts("mill-motor", "Mill", "motion",
                     MEASURE_YOURS + "The motor of a mill or a router with two wires for its supply, on which nothing but the current decides whether it turns. A mill with a plug for the wall: draw the "
                                     "wires behind its own supply",
                     {"mill", "spindle", "router", "motor"},
                     wired("M", "MOTOR", {{{"1", "wire", {}}, {-5, 0, 0}}, {{"2", "wire", {}}, {5, 0, 0}}}), CHECKED_SAFETY);
    one.electronic->insert_or_assign("symbol", text("motor"));
    one.exposed = {"body", "height"};
    one.settings = Object{{"body", labelled("Diameter", "5 mm", "200 mm")}, {"height", labelled("Length", "10 mm", "500 mm")}};
    return file(one, drawing);
}

/** A rectangle of the pocket, `along` and `across` the battery, whose end with the wires is at x = 0. */
Value pocket(const std::string &along, const std::string &across, const std::string &top, const std::string &depth, const std::string &x = "length / 2", const std::string &y = "0 mm") {
    return Value{Object{{"shape", text("slot")}, {"diameter", text(along)}, {"length", text(across)}, {"top", text(top)}, {"depth", text(depth)}, {"x", text(x)}, {"y", text(y)}}};
}

/** A flat battery that lies on a floor in a pocket of ribs, held by a strap through two slots (R-ELEC-036 C1). Its wires leave at x = 0. */
File battery() {
    Drawing drawing("battery");
    drawing.setting("length", "60 mm", true);
    drawing.setting("width", "40 mm", true);
    drawing.setting("height", "8 mm", true);
    drawing.setting("clearance", "1 mm", true);
    drawing.setting("floor", "10 mm", true);
    block_from_wires(drawing);
    auto one = facts("lipo-battery", "LiPo battery", "power",
                     "The sizes and capacities of the named ones are those of the makers' pages: adafruit.com/product/2011 and /328, shop.pimoroni.com/products/lipo-battery-pack; both say that a protection "
                     "circuit is built in. For any other battery, such as one of 4000 mAh, measure yours and type its sizes. The ribs of 4 mm, the clearance of 1 mm and the slots for a strap of up to 20 mm "
                     "are HackCAD's own and no maker's: a flat battery can swell, ask the data sheet of yours how much room it needs. Do not strike, crush, puncture or short it "
                     "(learn.adafruit.com/li-ion-and-lipoly-batteries)",
                     {"battery", "lipo", "li-ion", "lithium", "accumulator", "power"},
                     wired("BT", "BATTERY", {{{"+", "+", "supply", power("source")}, {0, 3, 2}}, {ground("-"), {0, -3, 2}}}), CHECKED_SAFETY);
    one.electronic->insert_or_assign("rules", Value{Array{text("battery")}});
    one.exposed = {"length", "width", "height", "clearance", "floor"};
    one.settings = Object{{"length", labelled("Length", "5 mm", "300 mm")},
                          {"width", labelled("Width", "5 mm", "200 mm")},
                          {"height", labelled("Thickness", "1 mm", "100 mm")},
                          {"clearance", labelled("Clearance on each side", "0 mm", "20 mm")},
                          {"floor", labelled("Depth of the strap slots", "1 mm", "60 mm")}};
    const auto size = [](const char *length, const char *width, const char *height) { return std::map<std::string, std::string>{{"length", length}, {"width", width}, {"height", height}}; };
    // The one in the middle is offered first.
    one.rows = {{"Adafruit 2011, 2000 mAh", size("60 mm", "36 mm", "7 mm")},
                {"Adafruit 328, 2500 mAh", size("60 mm", "50 mm", "7.3 mm")},
                {"Pimoroni 150 mAh", size("27 mm", "20.5 mm", "4.3 mm")},
                {"Your own size, 60 × 40 × 8 mm to start", size("60 mm", "40 mm", "8 mm")},
                {"Pimoroni 500 mAh", size("37 mm", "30.5 mm", "5.3 mm")},
                {"Pimoroni 1200 mAh", size("64 mm", "35.5 mm", "5.3 mm")},
                {"Pimoroni 2000 mAh", size("60 mm", "42.5 mm", "8.3 mm")}};
    // The strap goes across the battery, through a slot of 22 × 3 mm outside each long rib.
    const std::string beside = "width / 2 + clearance + 5.5 mm";
    one.footprint = {pocket("22 mm", "3 mm", "0 mm", "floor", "length / 2", beside), pocket("22 mm", "3 mm", "0 mm", "floor", "length / 2", "-(" + beside + ")")};
    one.mount = Object{{"name", text("Battery pocket")},
                       {"add", Value{Array{pocket("length + 2 * clearance + 4 mm", "width + 2 * clearance + 4 mm", "4 mm", "4 mm")}}},
                       {"cut", Value{Array{pocket("length + 2 * clearance", "width + 2 * clearance", "4 mm", "4 mm")}}}};
    one.mode = "mount";
    return file(one, drawing);
}

} // namespace

std::vector<File> safety_parts() { return {estop(), motor_supply_unit(), mill(), battery()}; }

} // namespace recipes
