#include "tool_words.h"

#include <QCoreApplication>
#include <QHash>

#include <algorithm>
#include <utility>

namespace {

/** The words of one tool as they are in the source, in English. */
struct Entry {
    const char *id, *line, *brief;
    const char *otherNames; ///< With commas.
    int key = 0;
    const char *picture = "";
    ToolRegister::Uses uses = ToolRegister::Nothing | ToolRegister::Body;
    ToolRegister::Uses asks = {};
    const char *onFlatFaces = ""; ///< Its name while only flat faces are selected, as Extrude is Push-pull then (SCR-MODEL-05 I1).
};

constexpr auto NOTHING = ToolRegister::Nothing;
constexpr auto FLAT = ToolRegister::FlatFace;
constexpr auto FACE = ToolRegister::Face;
constexpr auto EDGE = ToolRegister::Edge;
constexpr auto SKETCH = ToolRegister::Sketch; ///< The tools that turn a sketch into a part take a finished one (#249).
constexpr auto ANYTHING = NOTHING | FACE | EDGE | ToolRegister::Vertex | ToolRegister::Body | SKETCH; ///< It starts whatever is selected.

// The other names are searched for and never shown. A translation may have more or fewer of them.
const Entry ENTRIES[] = {
    {"sketch", QT_TRANSLATE_NOOP("ToolWords", "Draw lines and shapes on a plane or a flat face"),
     QT_TRANSLATE_NOOP("ToolWords", "Draw on a plane"),
     QT_TRANSLATE_NOOP("ToolWords", "draw, 2D, profile, outline"), Qt::Key_S, "tool-sketch", ANYTHING}, // a selection it cannot use is dropped (R-SKT-051 C1)
    {"extrude", QT_TRANSLATE_NOOP("ToolWords", "Give a sketch or a flat face a height"),
     QT_TRANSLATE_NOOP("ToolWords", "Give a sketch height"),
     QT_TRANSLATE_NOOP("ToolWords", "push, pull, push-pull, pad, boss, thicken, raise"), Qt::Key_E, "tool-extrude", NOTHING | ToolRegister::Body | FLAT | SKETCH, {},
     QT_TRANSLATE_NOOP("ToolWords", "Push-pull")},
    {"revolve", QT_TRANSLATE_NOOP("ToolWords", "Turn a sketch around an axis"),
     QT_TRANSLATE_NOOP("ToolWords", "Spin a sketch around"),
     QT_TRANSLATE_NOOP("ToolWords", "lathe, turn, rotate, spin"), Qt::Key_R, "tool-revolve", NOTHING | ToolRegister::Body | SKETCH},
    {"sweep", QT_TRANSLATE_NOOP("ToolWords", "Move a sketch along a path, as a pipe or a handle"),
     QT_TRANSLATE_NOOP("ToolWords", "Move a sketch along curves"),
     QT_TRANSLATE_NOOP("ToolWords", "pipe, tube, path, rail, handle, wire"), 0, "tool-sweep", NOTHING | ToolRegister::Body | SKETCH},
    {"loft", QT_TRANSLATE_NOOP("ToolWords", "Blend from one sketch to the next, as a funnel or a spout"),
     QT_TRANSLATE_NOOP("ToolWords", "Blend between sketches"),
     QT_TRANSLATE_NOOP("ToolWords", "blend, transition, funnel, spout, morph"), 0, "tool-loft", NOTHING | ToolRegister::Body | SKETCH},
    {"hole", QT_TRANSLATE_NOOP("ToolWords", "Drill a hole into a flat face"),
     QT_TRANSLATE_NOOP("ToolWords", "Drill a hole"),
     QT_TRANSLATE_NOOP("ToolWords", "drill, bore, countersink, screw hole"), Qt::Key_H, "tool-hole", NOTHING | ToolRegister::Body | FLAT, FLAT},
    {"edges", QT_TRANSLATE_NOOP("ToolWords", "Round edges, or cut them at an angle"),
     QT_TRANSLATE_NOOP("ToolWords", "Round an edge"),
     QT_TRANSLATE_NOOP("ToolWords", "fillet, round, rounding, radius, bevel, blend"), Qt::Key_F, "tool-fillet", NOTHING | ToolRegister::Body | FACE | EDGE,
     EDGE},
    {"chamfer", QT_TRANSLATE_NOOP("ToolWords", "Cut edges at an angle"),
     QT_TRANSLATE_NOOP("ToolWords", "Bevel an edge"), QT_TRANSLATE_NOOP("ToolWords", "bevel, break edge"),
     Qt::Key_C, "", NOTHING | ToolRegister::Body | FACE | EDGE, EDGE},
    {"pattern", QT_TRANSLATE_NOOP("ToolWords", "Repeat something in rows or around a circle"),
     QT_TRANSLATE_NOOP("ToolWords", "Repeat a feature"),
     QT_TRANSLATE_NOOP("ToolWords", "array, repeat, copy, grid, mirror"), Qt::Key_P, "tool-pattern"},
    {"mirror", QT_TRANSLATE_NOOP("ToolWords", "Makes a matching copy on the other side"), // R-FEAT-019 C6
     QT_TRANSLATE_NOOP("ToolWords", "Copy to the other side"),
     QT_TRANSLATE_NOOP("ToolWords", "mirror, flip, symmetry, symmetric, reflect"), 0, "tool-mirror"},
    {"combine", QT_TRANSLATE_NOOP("ToolWords", "Join bodies, or cut one with another"),
     QT_TRANSLATE_NOOP("ToolWords", "Join or cut bodies"),
     QT_TRANSLATE_NOOP("ToolWords", "union, join, subtract, difference, intersect, boolean, merge")},
    {"measure", QT_TRANSLATE_NOOP("ToolWords", "Read lengths, angles and distances"),
     QT_TRANSLATE_NOOP("ToolWords", "Measure lengths and angles"),
     QT_TRANSLATE_NOOP("ToolWords", "ruler, distance, length, calipers"), int(Qt::SHIFT) | int(Qt::Key_M), "",
     ANYTHING}, // whatever is selected, it measures (R-VIEW-012 C1)
    {"text", QT_TRANSLATE_NOOP("ToolWords", "Put letters on a face"),
     QT_TRANSLATE_NOOP("ToolWords", "Put letters on faces"),
     QT_TRANSLATE_NOOP("ToolWords", "letters, label, emboss, font, logo, SVG, DXF, drawing, stencil"), 0, "tool-text",
     NOTHING | FACE | ToolRegister::Body | SKETCH},
    {"engrave", QT_TRANSLATE_NOOP("ToolWords", "Sink letters, a drawing or a measuring scale into a face"),
     QT_TRANSLATE_NOOP("ToolWords", "Sink letters or scales"),
     QT_TRANSLATE_NOOP("ToolWords", "letters, ruler, scale, fence scale, router table, SVG, DXF, artwork, carve"), 0, "tool-engrave",
     NOTHING | FACE | ToolRegister::Body | SKETCH},
    {"inlay", QT_TRANSLATE_NOOP("ToolWords", "Make a pocket in a face and the insert that fits into it"),
     QT_TRANSLATE_NOOP("ToolWords", "Make pocket and insert"),
     QT_TRANSLATE_NOOP("ToolWords", "inlay, marquetry, insert, compass rose, pocket, SVG, DXF"), 0, "tool-inlay", NOTHING | ToolRegister::Body | FLAT | SKETCH},
    {"carved_relief", QT_TRANSLATE_NOOP("ToolWords", "Carve a grayscale picture, or the surface of a model, as a body"),
     QT_TRANSLATE_NOOP("ToolWords", "Picture or model, carved"),
     QT_TRANSLATE_NOOP("ToolWords", "relief, depth map, heightmap, 3D carving, picture, photo, image, lithophane, bas-relief, grayscale"), 0, "tool-carved_relief", NOTHING | ToolRegister::Body | FLAT},
    {"cut_list", QT_TRANSLATE_NOOP("ToolWords", "List the parts to cut, what lumber to buy, and how the parts lie on the sheets"),
     QT_TRANSLATE_NOOP("ToolWords", "List parts and lumber"),
     QT_TRANSLATE_NOOP("ToolWords", "cut list, parts list, board feet, lumber order, shopping list, sheet layout, nesting, kerf, CSV"), 0, "tool-cut_list",
     ANYTHING}, // the chosen parts are marked in it (R-WOOD-016 C7)
    {"print_plans", QT_TRANSLATE_NOOP("ToolWords", "Print plans to build from: every part with its sizes, the joints, the cut list and templates at full size"),
     QT_TRANSLATE_NOOP("ToolWords", "Print plans to build from"),
     QT_TRANSLATE_NOOP("ToolWords", "plan set, plans, PDF, blueprint, part drawings, shop drawings, dimensions, template, instructions"), 0, "tool-print_plans",
     ANYTHING},
    {"cut_from_stock", QT_TRANSLATE_NOOP("ToolWords", "Take a board or a panel from the lumber you can buy"),
     QT_TRANSLATE_NOOP("ToolWords", "Take boards from stock"),
     QT_TRANSLATE_NOOP("ToolWords", "lumber, board, panel, plywood, stock"), 0, "tool-cut_from_stock", NOTHING},
    {"metal_bar", QT_TRANSLATE_NOOP("ToolWords", "Make a part of a metal bar, plate, tube or angle in a size you can buy"),
     QT_TRANSLATE_NOOP("ToolWords", "Take metal from stock"),
     QT_TRANSLATE_NOOP("ToolWords", "metal, aluminium, aluminum, steel, stainless, brass, flat bar, plate, round, tube, angle, stock"), 0, "tool-metal_bar", NOTHING},
    {"joinery", QT_TRANSLATE_NOOP("ToolWords", "Join boards with dowels, dadoes or tenons"),
     QT_TRANSLATE_NOOP("ToolWords", "Join boards together"),
     QT_TRANSLATE_NOOP("ToolWords", "joint, dado, rabbet, dowel, tenon, mortise, biscuit, pocket screw"), 0, "tool-joinery", NOTHING | FACE | ToolRegister::Body},
    {"glue_up", QT_TRANSLATE_NOOP("ToolWords", "Glue boards side by side to a wide panel, such as a table top"),
     QT_TRANSLATE_NOOP("ToolWords", "Glue boards into a panel"),
     QT_TRANSLATE_NOOP("ToolWords", "glue, boards, table top, wide panel, edge joint, rings"), 0, "tool-glue_up", NOTHING},
    {"cabinet", QT_TRANSLATE_NOOP("ToolWords", "Make a cabinet of five panels from its outside size, with its joints"),
     QT_TRANSLATE_NOOP("ToolWords", "Make a cabinet from sizes"),
     QT_TRANSLATE_NOOP("ToolWords", "cabinet, carcass, box, cupboard, plywood, dado"), 0, "tool-cabinet", NOTHING},
    {"drawers", QT_TRANSLATE_NOOP("ToolWords", "Fill a cabinet with drawers: fronts, boxes and slides"),
     QT_TRANSLATE_NOOP("ToolWords", "Add drawers to a cabinet"),
     QT_TRANSLATE_NOOP("ToolWords", "drawer, slides, fronts, runners, chest"), 0, "tool-drawers", NOTHING | FACE | ToolRegister::Body},
    {"turning", QT_TRANSLATE_NOOP("ToolWords", "Draw half of the outline of a table leg, and turn a square blank to it"),
     QT_TRANSLATE_NOOP("ToolWords", "Shape a leg for turning"),
     QT_TRANSLATE_NOOP("ToolWords", "lathe, table leg, spindle, turned, round leg, bead, cove, taper"), 0, "tool-turning", NOTHING | ToolRegister::Body | FLAT},
    {"arrange", QT_TRANSLATE_NOOP("ToolWords", "Move parts to where they belong"),
     QT_TRANSLATE_NOOP("ToolWords", "Move parts into place"),
     QT_TRANSLATE_NOOP("ToolWords", "move, place, align, position")},
    {"exploded_view", QT_TRANSLATE_NOOP("ToolWords", "Find gaps and overlaps in the joints, and pull the parts apart to show how they go together"),
     QT_TRANSLATE_NOOP("ToolWords", "Check joints and build order"),
     QT_TRANSLATE_NOOP("ToolWords", "gap, overlap, clash, exploded view, explode, build order, assembly instructions"), 0, "tool-exploded_view",
     NOTHING | FACE | ToolRegister::Body},
    {"split", QT_TRANSLATE_NOOP("ToolWords", "Cut a part that is too large for the printer, with pins to align it"),
     QT_TRANSLATE_NOOP("ToolWords", "Cut a large part"),
     QT_TRANSLATE_NOOP("ToolWords", "cut, divide, halves, alignment pins, dovetail, screw boss, lip, groove, two-part enclosure, case"), 0,
     "tool-split", NOTHING | FACE | ToolRegister::Body, FACE},
    {"shell", QT_TRANSLATE_NOOP("ToolWords", "Make a body hollow, with walls of one thickness"),
     QT_TRANSLATE_NOOP("ToolWords", "Make a body hollow"),
     QT_TRANSLATE_NOOP("ToolWords", "hollow, wall, thickness"), 0, "tool-shell", NOTHING | FACE | ToolRegister::Body, FACE},
    {"draft", QT_TRANSLATE_NOOP("ToolWords", "Lean faces so that a part comes out of a mould"),
     QT_TRANSLATE_NOOP("ToolWords", "Lean faces for a mould"),
     QT_TRANSLATE_NOOP("ToolWords", "draft, taper, mould, mold, angle"), 0, "tool-draft", NOTHING | FACE | ToolRegister::Body, FACE},
    {"fits", QT_TRANSLATE_NOOP("ToolWords", "Leave the gap that parts need to slide or to hold"),
     QT_TRANSLATE_NOOP("ToolWords", "Leave room between parts"),
     QT_TRANSLATE_NOOP("ToolWords", "clearance, tolerance, gap, press fit, snug, socket, test fit"), 0,
     "tool-fit", NOTHING | FACE | ToolRegister::Body, FACE},
    {"print_features", QT_TRANSLATE_NOOP("ToolWords", "Snap fits, living hinges and springs, printed in place"),
     QT_TRANSLATE_NOOP("ToolWords", "Add snaps, hinges or springs"),
     QT_TRANSLATE_NOOP("ToolWords", "snap fit, clip, hook, catch, living hinge, flexure, spring, print in place"), 0,
     "tool-print_features", NOTHING | FACE | ToolRegister::Body, FACE},
    {"edge_profile", QT_TRANSLATE_NOOP("ToolWords", "Run a profile along edges, as a lip, a groove or a router bit"),
     QT_TRANSLATE_NOOP("ToolWords", "Run a profile along edges"),
     QT_TRANSLATE_NOOP("ToolWords", "lip, groove, gridfinity, stacking, router, roundover, ogee, cove, moulding, molding, rebate, rabbet"), 0,
     "tool-edge_profile", NOTHING | ToolRegister::Body | EDGE, EDGE},
    {"colour", QT_TRANSLATE_NOOP("ToolWords", "Give parts and faces a colour or a filament"),
     QT_TRANSLATE_NOOP("ToolWords", "Colour parts and faces"),
     QT_TRANSLATE_NOOP("ToolWords", "color, paint, filament, multi-color")},
    {"orient", QT_TRANSLATE_NOOP("ToolWords", "Choose the side that lies on the print bed"),
     QT_TRANSLATE_NOOP("ToolWords", "Choose the bed side"),
     QT_TRANSLATE_NOOP("ToolWords", "lay flat, rotate, bed, supports")},
    {"board", QT_TRANSLATE_NOOP("ToolWords", "Draw the outline of a circuit board, with its mounting holes"),
     QT_TRANSLATE_NOOP("ToolWords", "Draw a circuit board"),
     QT_TRANSLATE_NOOP("ToolWords", "PCB, circuit board"), 0, "tool-board", ANYTHING},
    {"place_part", QT_TRANSLATE_NOOP("ToolWords", "Put a module or a component on the board"),
     QT_TRANSLATE_NOOP("ToolWords", "Put parts on boards"),
     QT_TRANSLATE_NOOP("ToolWords", "component, module, sensor, chip"), 0, "tool-place_part", ANYTHING},
    {"route", QT_TRANSLATE_NOOP("ToolWords", "Connect pins with wires or traces"),
     QT_TRANSLATE_NOOP("ToolWords", "Connect pins with wires"),
     QT_TRANSLATE_NOOP("ToolWords", "wire, wiring, trace, net, connect"), Qt::Key_W, "tool-route", ANYTHING},
    {"place_from_case", QT_TRANSLATE_NOOP("ToolWords", "Line a part of the board up with an opening in the case"),
     QT_TRANSLATE_NOOP("ToolWords", "Align parts with the case"),
     QT_TRANSLATE_NOOP("ToolWords", "align, window, button hole, display, case"), 0, "tool-place_from_case", ANYTHING},
    {"enclosure", QT_TRANSLATE_NOOP("ToolWords", "Make a case that fits around the board"),
     QT_TRANSLATE_NOOP("ToolWords", "Make a fitting case"),
     QT_TRANSLATE_NOOP("ToolWords", "case, box, housing"), 0, "tool-enclosure", ANYTHING},
    {"cutout", QT_TRANSLATE_NOOP("ToolWords", "Cut openings in a shell for the buttons, sticks or ports of a board"),
     QT_TRANSLATE_NOOP("ToolWords", "Cut openings for buttons"),
     QT_TRANSLATE_NOOP("ToolWords", "button holes, D-pad, caps, port openings, USB"), 0, "tool-cutout", ANYTHING},
    {"design_check", QT_TRANSLATE_NOOP("ToolWords", "Look for mistakes in the wiring and on the board"),
     QT_TRANSLATE_NOOP("ToolWords", "Find wiring mistakes"),
     QT_TRANSLATE_NOOP("ToolWords", "DRC, ERC, verify, errors"), 0, "tool-design_check", ANYTHING},
    {"wiring", QT_TRANSLATE_NOOP("ToolWords", "Connect parts with wires, and list the wires with their lengths"),
     QT_TRANSLATE_NOOP("ToolWords", "List and add wires"),
     QT_TRANSLATE_NOOP("ToolWords", "wire list, wiring list, cable, harness, jumper, pin list"), 0, "tool-wiring", ANYTHING},
    {"pin_map", QT_TRANSLATE_NOOP("ToolWords", "Choose what each pin of the controller does"),
     QT_TRANSLATE_NOOP("ToolWords", "Pins of the controller"),
     QT_TRANSLATE_NOOP("ToolWords", "pinout, GPIO, Arduino, header, ADC, controller"), 0, "tool-pin_map", ANYTHING},
    {"mounting_plate", QT_TRANSLATE_NOOP("ToolWords", "Make one plate with standoffs that carries several modules"),
     QT_TRANSLATE_NOOP("ToolWords", "Carry modules on one plate"),
     QT_TRANSLATE_NOOP("ToolWords", "standoff, spacer, base plate, module holder, heat-set insert"), 0, "tool-mounting_plate", ANYTHING},
    {"reference_board", QT_TRANSLATE_NOOP("ToolWords", "Type the size, the holes and the ports of a board you have"),
     QT_TRANSLATE_NOOP("ToolWords", "Type a board you have"),
     QT_TRANSLATE_NOOP("ToolWords", "measure, module, circuit board, PCB, dummy, outline"), 0, "tool-reference_board", ANYTHING},
    {"hole_wizard", QT_TRANSLATE_NOOP("ToolWords", "Make holes for standard screws and taps"),
     QT_TRANSLATE_NOOP("ToolWords", "Holes for standard screws"),
     QT_TRANSLATE_NOOP("ToolWords", "tap, tapped hole, drill, clearance hole, counterbore"), 0, "tool-hole", NOTHING | ToolRegister::Body | FLAT, FLAT},
    {"thread", QT_TRANSLATE_NOOP("ToolWords", "Cut a thread on a shaft or into a hole"),
     QT_TRANSLATE_NOOP("ToolWords", "Cut a screw thread"),
     QT_TRANSLATE_NOOP("ToolWords", "screw, tap, die, bolt, pitch"), 0, "", NOTHING | ToolRegister::RoundFace, ToolRegister::RoundFace},
    {"pocket", QT_TRANSLATE_NOOP("ToolWords", "Cut a sketch into a face, to a depth"),
     QT_TRANSLATE_NOOP("ToolWords", "Cut a sketch down"),
     QT_TRANSLATE_NOOP("ToolWords", "cut, recess, slot, mill"), 0, "", NOTHING | ToolRegister::Body | FLAT, FLAT},
    {"tolerance", QT_TRANSLATE_NOOP("ToolWords", "Say how exact a size has to be"),
     QT_TRANSLATE_NOOP("ToolWords", "Say how exact"),
     QT_TRANSLATE_NOOP("ToolWords", "limits, precision, GD&T, fit, ISO 286, H7, press fit, sliding fit, plus minus"), 0, "tool-tolerance"},
    {"mark_machined", QT_TRANSLATE_NOOP("ToolWords", "Say which faces will be machined, and how smooth"),
     QT_TRANSLATE_NOOP("ToolWords", "Say what is machined"),
     QT_TRANSLATE_NOOP("ToolWords", "machined, finish, surface finish, roughness, Ra, milled, turned, ground"), 0, "tool-mark_machined", NOTHING | FACE, FACE},
    {"motion_parts", QT_TRANSLATE_NOOP("ToolWords", "Add rails, carriages, belts, screws and wheels"),
     QT_TRANSLATE_NOOP("ToolWords", "Add rails and belts"),
     QT_TRANSLATE_NOOP("ToolWords", "rail, carriage, lead screw, bearing, gear, belt"), 0, "tool-gear"},
    {"gear_pair", QT_TRANSLATE_NOOP("ToolWords", "Make two gears that fit each other, for a ratio such as 3 : 1"),
     QT_TRANSLATE_NOOP("ToolWords", "Make two gears"),
     QT_TRANSLATE_NOOP("ToolWords", "gears, spur gear, pinion, teeth, module, ratio, reduction, gearbox, involute"), 0, "tool-gear"},
    {"joints", QT_TRANSLATE_NOOP("ToolWords", "Say how two parts move against each other"),
     QT_TRANSLATE_NOOP("ToolWords", "Let parts move"),
     QT_TRANSLATE_NOOP("ToolWords", "hinge, slider, constraint, mate"), Qt::Key_M},
    {"links", QT_TRANSLATE_NOOP("ToolWords", "Make one movement follow another"),
     QT_TRANSLATE_NOOP("ToolWords", "Make movements follow"),
     QT_TRANSLATE_NOOP("ToolWords", "linkage, gear ratio, couple")},
    {"drive", QT_TRANSLATE_NOOP("ToolWords", "Move the parts through their travel"),
     QT_TRANSLATE_NOOP("ToolWords", "Move parts through travel"),
     QT_TRANSLATE_NOOP("ToolWords", "animate, motor, motion study")},
    {"job_setup", QT_TRANSLATE_NOOP("ToolWords", "Choose the machine, the stock and its zero point"),
     QT_TRANSLATE_NOOP("ToolWords", "Set up the machine"),
     QT_TRANSLATE_NOOP("ToolWords", "setup, stock, origin, zero, machine"), 0, "tool-job_setup", ANYTHING}, // the chosen part becomes the one to cut
    {"toolpaths", QT_TRANSLATE_NOOP("ToolWords", "Plan where the cutter goes"),
     QT_TRANSLATE_NOOP("ToolWords", "Plan the cutter's path"),
     QT_TRANSLATE_NOOP("ToolWords", "path, profile, contour, clearing, CAM, milling")},
    {"simulate", QT_TRANSLATE_NOOP("ToolWords", "Watch the cut before the machine makes it"),
     QT_TRANSLATE_NOOP("ToolWords", "Watch the cut first"),
     QT_TRANSLATE_NOOP("ToolWords", "preview, verify, collision")},
    {"post", QT_TRANSLATE_NOOP("ToolWords", "Write the file for the machine"),
     QT_TRANSLATE_NOOP("ToolWords", "Write the machine file"),
     QT_TRANSLATE_NOOP("ToolWords", "g-code, gcode, export, NC")},
    {"parameters", QT_TRANSLATE_NOOP("ToolWords", "Show the named values of the project and where they are used"),
     QT_TRANSLATE_NOOP("ToolWords", "Named values and formulas"),
     QT_TRANSLATE_NOOP("ToolWords", "variables, named values, formulas, equations, table"), 0, "",
     NOTHING | FACE | EDGE | ToolRegister::Vertex | ToolRegister::Body},
    {"pattern_making", QT_TRANSLATE_NOOP("ToolWords", "Make the pattern for a casting, with shrink and draft"),
     QT_TRANSLATE_NOOP("ToolWords", "Patterns for castings"),
     QT_TRANSLATE_NOOP("ToolWords", "casting, shrink, draft, mold, foundry")},
    {"casting_states", QT_TRANSLATE_NOOP("ToolWords", "Switch between the finished part, its pattern and the raw casting"),
     QT_TRANSLATE_NOOP("ToolWords", "Switch casting states"),
     QT_TRANSLATE_NOOP("ToolWords", "casting, raw, machined, states")},
};

} // namespace

ToolWords wordsOf(const QString &tool) {
    const auto id = tool.toUtf8();
    for (const auto &entry : ENTRIES) {
        if (entry.id != id)
            continue;
        const auto translated = [](const char *text) { return QCoreApplication::translate("ToolWords", text); };
        QStringList names;
        for (const auto &name : translated(entry.otherNames).split(QLatin1Char(','), Qt::SkipEmptyParts))
            names << name.trimmed();
        return {translated(entry.line), translated(entry.brief), names, entry.key ? QKeySequence(entry.key) : QKeySequence(),
                QString::fromLatin1(entry.picture), entry.uses, entry.asks,
                *entry.onFlatFaces ? translated(entry.onFlatFaces) : QString()};
    }
    return {{}, {}, {}, {}, {}, ToolRegister::Nothing | ToolRegister::Body, {}, {}};
}

QStringList wordProblems(const QList<std::pair<QString, ToolWords>> &tools) {
    QStringList problems;
    for (const auto &[id, words] : tools) {
        if (words.picture.isEmpty())
            problems << QStringLiteral("%1: no picture").arg(id);
        const auto count = words.brief.split(QLatin1Char(' '), Qt::SkipEmptyParts).size();
        if (count < 3 || count > 5)
            problems << QStringLiteral("%1: a description of %2 %3, not 3 to 5").arg(id).arg(count).arg(count == 1 ? QStringLiteral("word") : QStringLiteral("words"));
    }
    return problems;
}

QStringList toolsWithWords() {
    QStringList ids;
    for (const auto &entry : ENTRIES)
        ids << QString::fromLatin1(entry.id);
    return ids;
}

QStringList keyClashes(const QList<std::pair<QString, ToolWords>> &tools) {
    QList<std::pair<QKeySequence, QStringList>> byKey; // in the order of the tools, so the lines do not change between runs
    for (const auto &[id, words] : tools) {
        if (words.key.isEmpty())
            continue;
        auto it = std::find_if(byKey.begin(), byKey.end(), [&words](const auto &seen) { return seen.first == words.key; });
        if (it == byKey.end())
            byKey.append({words.key, {id}});
        else
            it->second << id;
    }
    QStringList clashes;
    for (const auto &[key, ids] : byKey)
        if (ids.size() > 1)
            clashes << QStringLiteral("%1: %2").arg(key.toString(QKeySequence::PortableText), ids.join(QStringLiteral(", ")));
    return clashes;
}
