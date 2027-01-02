#include "tool_guide.h"

#include <QCoreApplication>

#include <algorithm>
#include <iterator>

namespace {

/** A step as it is in the source, in English. */
struct Step {
    const char *text = nullptr;
    const char *pick = "";
    const char *rows = ""; ///< With spaces.
};

/** The help of one tool as it is in the source. */
struct Entry {
    const char *id;
    Step steps[7] = {};
    const char *brief = nullptr;
    const char *end = nullptr;
};

constexpr const char *FINISH = QT_TRANSLATE_NOOP("ToolGuide", "Press Enter to finish");
constexpr const char *CHOOSE_OPERATION = QT_TRANSLATE_NOOP("ToolGuide", "Choose what it does to the part");
constexpr const char *CLICK_PROFILE = QT_TRANSLATE_NOOP("ToolGuide", "Click the closed shape to use");
constexpr const char *CLICK_PLACE = QT_TRANSLATE_NOOP("ToolGuide", "Click where the hole goes");
constexpr const char *TYPE_SIZES = QT_TRANSLATE_NOOP("ToolGuide", "Type the sizes");
constexpr const char *TYPE_WALL = QT_TRANSLATE_NOOP("ToolGuide", "Type the wall thickness");
constexpr const char *CLICK_BOARD = QT_TRANSLATE_NOOP("ToolGuide", "Click the board");

// A tool of one step has only a brief line: there is nothing to tick before the click that does it.
const Entry ENTRIES[] = {
    {"sketch",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click a plane or a flat face to draw on"), "plane"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Draw a closed shape"), "shape"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Give it a size"), "size"}},
     nullptr,
     QT_TRANSLATE_NOOP("ToolGuide", "Finish the sketch")},
    {"extrude",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click a closed region or a flat face"), "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Drag the arrow or type the distance"), "", "SCR-MODEL-05.E2"},
      {CHOOSE_OPERATION, "", "SCR-MODEL-05.E6"}}},
    {"revolve",
     {{CLICK_PROFILE, "profile"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Click the line to turn it around"), "axis"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose how far it turns"), "", "SCR-MODEL-13.E3"},
      {CHOOSE_OPERATION, "", "SCR-MODEL-13.E9"}}},
    {"sweep",
     {{CLICK_PROFILE, "profile"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Click the path to follow"), "path"},
      {CHOOSE_OPERATION, "", "SCR-MODEL-13.E9"}}},
    {"loft",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click the first closed shape"), "profile"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Click the next closed shape"), "next"},
      {CHOOSE_OPERATION, "", "SCR-MODEL-13.E9"}}},
    {"hole",
     {{CLICK_PLACE, "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the kind of hole"), "", "SCR-MODEL-08.E1"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the screw or type the size"), "", "SCR-MODEL-08.E2 SCR-MODEL-08.E3"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose how deep it goes"), "", "SCR-MODEL-08.E4"}}},
    {"hole_wizard",
     {{CLICK_PLACE, "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the kind of hole"), "", "SCR-MACH-03.E1"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the standard of the screw"), "", "SCR-MACH-03.E2"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the screw"), "", "SCR-MACH-03.E3"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose how closely the screw fits"), "", "SCR-MACH-03.E6"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose how deep it goes"), "", "SCR-MACH-03.E4"}}},
    {"edges",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click the edges to round"), "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Drag the handle or type the radius"), "", "SCR-MODEL-06.E1"}}},
    {"chamfer",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click the edges to bevel"), "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Drag the handle or type the size"), "", "SCR-MODEL-06.E1"}}},
    {"shell",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click the faces to leave open"), "picked"},
      {TYPE_WALL, "", "SCR-MODEL-07.E1"}}},
    {"draft",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click the faces to lean"), "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Type the angle"), "", "SCR-MODEL-07.E7"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose which way the mould comes off"), "", "SCR-MODEL-07.E8"}}},
    {"split",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click the body to split"), "body"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Place the plane that splits it"), "plane", "SCR-MODEL-10.E2 splitOffset"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose what holds the two halves together"), "", "SCR-MODEL-10.E3"}}},
    {"pattern",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click what to repeat"), "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose rows or a circle"), "", "SCR-MODEL-11.E2"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose how many and how far apart"), "", "SCR-MODEL-11.E3 SCR-MODEL-11.E4"}}},
    {"mirror",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click what to mirror"), "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the plane to mirror it over"), "", "SCR-MODEL-11.E8"}}},
    {"combine",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click the body to keep"), "body"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Click the bodies to use on it"), "others"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose join, cut or intersect"), "", "SCR-MODEL-11.E10"}}},
    {"edge_profile",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Pick the sketch of the profile"), "sketch"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Click the edges to run it along"), "edges"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose whether it adds or cuts"), "", "SCR-MODEL-12.E3"}}},
    {"fits",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click the part that goes in"), "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the fit"), "", "SCR-MODEL-09.E2"}}},
    {"print_features",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Choose what to add"), "", "printFeatureMake"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Click where it goes"), "picked"},
      {TYPE_SIZES, "", "SCR-MODEL-15.E1 SCR-MODEL-15.E2 SCR-MODEL-15.E3"}}},
    {"text",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Type the text, or choose a drawing"), "", "SCR-MODEL-14.E1 SCR-MODEL-14.E2"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Click the face it goes on"), "face"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Type how wide it is"), "", "SCR-MODEL-14.E3"}}},
    {"engrave",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Choose what to engrave"), "", "SCR-MODEL-14.E1 SCR-MODEL-14.E2"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Click the face it goes on"), "face"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Type how wide it is"), "", "SCR-MODEL-14.E3"}}},
    {"carved_relief",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Choose a picture, or use a model"), "picture"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Type how wide and how deep it is"), "", "DLG-CAM-05.E2"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose whether white or black is high"), "", "DLG-CAM-05.E4"}}},
    {"joinery",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click two parts that meet"), "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the joint"), "", "SCR-WOOD-03.E1"},
      {TYPE_SIZES, "", "SCR-WOOD-03.E3"}}},
    {"inlay",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click a closed shape, or drop a drawing"), "shape"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Type how deep the pocket is"), "", "SCR-WOOD-07.E1"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the wood of the insert"), "", "SCR-WOOD-07.E2"}}},
    {"cabinet",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Type the outside size"), "", "DLG-WOOD-01.E1"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose how the panels are joined"), "", "DLG-WOOD-01.E2"}}},
    {"drawers",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click a cabinet"), "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose how many drawers"), "", "DLG-WOOD-01.E4"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the slides"), "", "DLG-WOOD-01.E5"}}},
    {"glue_up",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Type the size of the panel"), "", "SCR-WOOD-05.E1"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the widths of the boards"), "", "SCR-WOOD-05.E2"}}},
    {"cut_from_stock",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Pick a stock in the library"), "stock"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Drag the part on it, then type its size"), "outline"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Name the part"), "", "SCR-WOOD-02.E4"}}},
    {"metal_bar",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Pick a bar in the library"), "picked"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Type the length"), "", "SCR-MACH-01.E4"}}},
    {"tolerance",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click a round face or a size"), "size"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose how the size may be off"), "", "SCR-MACH-02.E1 SCR-MACH-02.E2 SCR-MACH-02.E3 SCR-MACH-02.E4"}}},
    {"mark_machined",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Choose the finish"), "", "SCR-MACH-04.E1"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Click the faces to machine"), "faces"}}},
    {"measure",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click a point, edge or face"), "first"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Click a second one for the distance"), "second"}},
     nullptr,
     QT_TRANSLATE_NOOP("ToolGuide", "Press Esc to clear")},
    {"mounting_plate",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Drag modules from the Electronics shelf"), "modules"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the size of the plate"), "", "DLG-ELEC-06.E2"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose the standoffs"), "", "DLG-ELEC-06.E3"}}},
    {"enclosure",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Click a board or a mounting plate"), "board"},
      {TYPE_WALL, "", "DLG-ELEC-03.E2"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Choose how the lid closes"), "", "DLG-ELEC-03.E5"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Look through the openings"), "", "DLG-ELEC-03.E7"}}},
    {"cutout",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Choose what the openings are for"), "", "DLG-ELEC-04.E7"},
      {CLICK_BOARD, "board"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Click the shell the openings go into"), "shell"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Look through the openings"), "", "DLG-ELEC-04.E1 DLG-ELEC-04.E9"}}},
    {"reference_board",
     {{QT_TRANSLATE_NOOP("ToolGuide", "Type the size of the board"), "", "DLG-ELEC-07.E1"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Type where its holes are"), "", "DLG-ELEC-07.E2"},
      {QT_TRANSLATE_NOOP("ToolGuide", "Type how high its tallest part is"), "", "DLG-ELEC-07.E4"}}},
    // One step.
    {"turning", {}, QT_TRANSLATE_NOOP("ToolGuide", "Click a long side of a square blank")},
    {"board", {}, QT_TRANSLATE_NOOP("ToolGuide", "Choose the board and press Enter")},
    {"place_part", {}, QT_TRANSLATE_NOOP("ToolGuide", "Click where the part goes")},
    {"place_from_case", {}, QT_TRANSLATE_NOOP("ToolGuide", "Choose the part and its opening")},
    {"route", {}, QT_TRANSLATE_NOOP("ToolGuide", "Click a pad, then the next one")},
    {"wiring", {}, QT_TRANSLATE_NOOP("ToolGuide", "Drag from pin to pin")},
    {"pin_map", {}, QT_TRANSLATE_NOOP("ToolGuide", "Choose a pin for each signal")},
    {"exploded_view", {}, QT_TRANSLATE_NOOP("ToolGuide", "Drag the slider to pull the parts apart")},
    {"design_check", {}, QT_TRANSLATE_NOOP("ToolGuide", "Look through the list")},
    {"gear_pair", {}, QT_TRANSLATE_NOOP("ToolGuide", "Choose the two gears")},
    {"parameters", {}, QT_TRANSLATE_NOOP("ToolGuide", "Type a name and a value")},
    {"job_setup", {}, QT_TRANSLATE_NOOP("ToolGuide", "Choose the machine")},
    {"cut_list", {}, QT_TRANSLATE_NOOP("ToolGuide", "Look through the list")},
    {"print_plans", {}, QT_TRANSLATE_NOOP("ToolGuide", "Choose the pages to print")},
};

QString words(const char *source) { return source ? QCoreApplication::translate("ToolGuide", source) : QString(); }

} // namespace

ToolGuide guideOf(const QString &tool) {
    const auto *found = std::ranges::find_if(ENTRIES, [&](const Entry &entry) { return tool == QLatin1StringView(entry.id); });
    if (found == std::end(ENTRIES))
        return {};
    ToolGuide guide{{}, words(found->brief), words(found->end ? found->end : FINISH)};
    for (const auto &step : found->steps)
        if (step.text)
            guide.steps << GuideStep{words(step.text), QString::fromLatin1(step.pick),
                                     QString::fromLatin1(step.rows).split(QLatin1Char(' '), Qt::SkipEmptyParts)};
    return guide;
}

QStringList toolsWithGuide() {
    QStringList ids;
    for (const auto &entry : ENTRIES)
        ids << QString::fromLatin1(entry.id);
    return ids;
}
