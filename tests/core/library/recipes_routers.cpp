// The recipes of the shelf Router bases (R-LIB-016 C1): insert plates of router tables, and the hole patterns of routers by maker
// and model. Every size is one that its maker or a maker of plates published; where, and when it was checked, stands in the `source`.
// A model without a complete published pattern and screw is not here. To add one, add a row and run `library_maker data/library`.
#include "drawing.h"

#include "core/library/plate.h"

#include <string>
#include <vector>

namespace recipes {
namespace {

using Point = kernel::Point2;

constexpr double INCH = 25.4;
constexpr auto CHECKED = "; checked 2026-12-28";

/** An insert plate of a router table, in inches. */
struct Plate {
    std::string id, name, source;
    double width, length, thickness, corner, opening;
    std::vector<std::string> tags;
};

const std::vector<Plate> &plates() {
    static const std::vector<Plate> all{
        // The first one also carries the patterns of the bases.
        {.id = "router-plate-jessem-03100",
         .name = "Insert plate JessEm Rout-R-Plate 03100, 03101",
         .source = "JessEm Tool Company, Rout-R-Plate user manual, model 03100/03101; opening: the largest of its three rings",
         .width = 9.25,
         .length = 11.75,
         .thickness = 0.375,
         .corner = 0.75,
         .opening = 2.5,
         .tags = {"jessem", "rout-r-plate", "03100", "03101"}},
        {.id = "router-plate-kreg-prs4038",
         .name = "Insert plate Kreg PRS4038",
         .source = "Kreg Tool Company, PRS4038 product page and manual, corner radius from the maker's answer there; opening: the largest "
                   "of its three rings",
         .width = 9.25,
         .length = 11.75,
         .thickness = 0.375,
         .corner = 0.75,
         .opening = 2.625,
         .tags = {"kreg", "prs4038"}},
        {.id = "router-plate-woodhaven-147",
         .name = "Insert plate Woodhaven 147",
         .source = "Woodhaven, Router Plates and 147 Insert Plate, instruction sheet of 4/14/16",
         .width = 9.25,
         .length = 11.75,
         .thickness = 0.375,
         .corner = 0.75,
         .opening = 3.625,
         .tags = {"woodhaven", "147"}},
        {.id = "router-plate-woodhaven-small",
         .name = "Insert plate Woodhaven 7 3/4 × 10 1/4 in",
         .source = "Woodhaven, Router Plates and 147 Insert Plate, instruction sheet of 4/14/16",
         .width = 7.75,
         .length = 10.25,
         .thickness = 0.375,
         .corner = 0.75,
         .opening = 2,
         .tags = {"woodhaven"}},
    };
    return all;
}

/** The screw of a router and the hole for it, in mm: what the Hole tool makes for the screw. It has no 5/16 in; that one is ours. */
struct Screw {
    std::string name;
    double hole;
};

/** The hole pattern of the routers of one maker, or of several with the same one. */
struct Base {
    std::string id, models;
    std::vector<std::string> tags;
    std::vector<Point> holes; ///< In mm from the middle of the bit, as the maker's drawing shows them.
    Screw screw;
    std::string source; ///< Of the holes and the screw.
};

/** In mm, from inches. */
std::vector<Point> in_mm(std::vector<Point> inches) {
    for (auto &[x, y] : inches) {
        x *= INCH;
        y *= INCH;
    }
    return inches;
}

/** Holes at even steps around a circle of a radius in inches. */
std::vector<Point> around(int count, double radius) { return library::on_circle(count, 2 * radius * INCH); }

/** One hole above the middle and two below it. */
std::vector<Point> three(double above, double aside, double below) { return in_mm({{0, above}, {-aside, -below}, {aside, -below}}); }

/** The corners of a rectangle about the middle. */
std::vector<Point> four(double aside, double up) { return in_mm({{aside, up}, {-aside, up}, {-aside, -up}, {aside, -up}}); }

const std::string JESSEM_MANUAL = "JessEm Tool Company, Rout-R-Plate user manual, model 03100/03101, pages 4 to 6 (holes and screw)";
const std::string OTHER_MANUALS = "Rockler router base diagram C and Woodhaven plate sheet of 4/14/16 (holes), JessEm Mast-R-Plate manual "
                                  "03110 (screw); the holes are 1/32 in wider than the screw";

std::vector<Base> bases() {
    const Screw m4{"M4", 4.5}, m5{"M5", 5.5}, m6{"M6", 6.6};
    const Screw no_8{"#8-32", 0.177 * INCH}, no_10{"#10-24", 0.201 * INCH}, five_sixteenths{"5/16-18", 11.0 / 32 * INCH};
    const auto &jessem = JESSEM_MANUAL;
    return {
        {"bosch-1604-1617evs", "Bosch 1604, 1617EVS", {"bosch", "1604", "1617evs"}, four(1 + 59.0 / 64, 1 + 59.0 / 64), m4, jessem},
        {"bosch-1611-1615", "Bosch 1611, 1615, Fein RT-1800", {"bosch", "1611", "1615", "fein", "rt-1800"},
         three(2 + 61.0 / 64, 2 + 17.0 / 64, 19.0 / 32), m6, jessem},
        {"bosch-1613-1450", "Bosch 1613, 1450", {"bosch", "1613", "1450"}, three(2 + 61.0 / 64, 2 + 11.0 / 64, 1 + 17.0 / 64), m4, jessem},
        {"dewalt-610", "DeWalt 610, Elu 2721", {"dewalt", "610", "dw610", "elu", "2721"}, three(2.5, 2 + 11.0 / 64, 1 + 15.0 / 64), no_8,
         jessem},
        {"dewalt-624-625", "DeWalt 624, 625, Elu 3337, 3338, 3339",
         {"dewalt", "624", "625", "dw624", "dw625", "elu", "3337", "3338", "3339"},
         three(2 + 61.0 / 64, 2 + 17.0 / 64, 19.0 / 32), m6, jessem},
        {"freud-ft2000", "Freud FT2000", {"freud", "ft2000"}, three(2 + 45.0 / 64, 2 + 1.0 / 16, 1 + 5.0 / 32), m6, jessem},
        {"hitachi-m12v", "Hitachi M12V", {"hitachi", "m12v"}, four(2 + 37.0 / 64, 1 + 13.0 / 16), m5, jessem},
        {"hitachi-tr12", "Hitachi TR12", {"hitachi", "tr12"}, around(4, 3 + 5.0 / 32), m5, jessem},
        {"makita-3612b", "Makita 3600, 3612B", {"makita", "3600", "3612b"}, four(1 + 43.0 / 64, 1 + 43.0 / 64), m4, jessem},
        {"makita-3621", "Makita 3621BR, 3621C", {"makita", "3621br", "3621c"}, four(2 + 61.0 / 64, 1 + 13.0 / 16), m4, jessem},
        {"milwaukee", "Milwaukee, 5 1/2 in circle", {"milwaukee"}, around(4, 2.75), no_8,
         jessem + "; it names no model, so check the holes against your router"},
        {"porter-cable-690", "Porter-Cable 100, 536, 690 to 693, 890, 892",
         {"porter-cable", "100", "536", "690", "691", "692", "693", "890", "892"}, around(3, 2 + 5.0 / 16), no_10,
         jessem + "; 890 and 892: Rockler router base diagram A, Woodhaven plate sheet of 4/14/16, screw from JessEm Mast-R-Plate manual 03110"},
        {"porter-cable-7518", "Porter-Cable 518, 520, 7518, 7519, 7538, 7539",
         {"porter-cable", "518", "520", "7518", "7519", "7538", "7539"}, around(4, 2 + 7.0 / 8), m5,
         jessem + "; JessEm's Mast-R-Plate manual 03110 names 1/4 in shoulder screws for the 7518, so check yours"},
        {"ryobi-180", "Ryobi 180", {"ryobi", "180"},
         in_mm({{2.125, 1 + 15.0 / 32}, {-2 - 3.0 / 64, 1 + 15.0 / 32}, {-2 - 3.0 / 64, -1 - 15.0 / 32}, {2.125, -1 - 15.0 / 32}}), m5, jessem},
        {"ryobi-re600-500", "Ryobi RE-600 (old), 500, 501", {"ryobi", "re-600", "re600", "500", "501"},
         in_mm({{2.125, 1 + 47.0 / 64}, {-2.125, 1 + 47.0 / 64}, {-2 - 21.0 / 64, -1 - 47.0 / 64}, {2 + 21.0 / 64, -1 - 47.0 / 64}}), m4, jessem},
        {"triton-tra001", "Triton TRA001, MOF001", {"triton", "tra001", "mof001"}, around(4, 2 + 7.0 / 8), five_sixteenths,
         OTHER_MANUALS},
    };
}

/** The words people find a part of the shelf by: its own, and what the shelf is about. */
std::vector<std::string> tags_of(std::vector<std::string> own, const char *kind) {
    for (const auto *one : {kind, "router", "router table"})
        own.emplace_back(one);
    return own;
}

/** The blank of a plate, in mm. */
library::Plate blank(const Plate &plate) {
    return {.width = plate.width * INCH,
            .height = plate.length * INCH,
            .corner = plate.corner * INCH,
            .thickness = plate.thickness * INCH,
            .opening = plate.opening * INCH};
}

File file_of(const library::PlateFacts &facts, const library::Plate &plate) {
    return {facts.id + ".json", json::write(library::plate_file(facts, plate)) + "\n"};
}

/** An insert plate; what it cuts into the table is the recess that it lies in. */
File insert_plate(const Plate &plate) {
    return file_of({.id = plate.id,
                    .name = plate.name,
                    .source = plate.source + CHECKED,
                    .bom = plate.name,
                    .tags = tags_of(plate.tags, "insert plate"),
                    .bought = true,
                    .recess = true},
                   blank(plate));
}

/** The base of a router: a plate with its holes. What it cuts into a table or a plate are the holes and the opening. */
File router_base(const Base &base) {
    auto plate = blank(plates().front());
    plate.hole = base.screw.hole;
    plate.holes = base.holes;
    return file_of({.id = "router-base-" + base.id,
                    .name = "Router base " + base.models,
                    .source = base.source + "; plate and opening as JessEm 03100" + CHECKED,
                    .screw = base.screw.name,
                    .bom = "Router base plate " + base.models,
                    .tags = tags_of(base.tags, "router base"),
                    .bought = true},
                   plate);
}

} // namespace

std::vector<File> router_plates() {
    std::vector<File> files;
    for (const auto &plate : plates())
        files.push_back(insert_plate(plate));
    for (const auto &base : bases())
        files.push_back(router_base(base));
    return files;
}

} // namespace recipes
