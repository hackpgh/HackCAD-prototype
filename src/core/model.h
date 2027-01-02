/**
 * @file
 * What a document says at one moment: its parts and their features (M-DOC-1). Intent only; shapes are computed from it.
 */
#pragma once

#include "core/assembly/instance.h"
#include "core/drawing/sheet.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/json.h"
#include "core/params/expression.h"
#include "core/refusal.h"
#include "core/units.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace assembly {
struct Mate;
struct Placing;
struct MotionLink;
struct MotorDrive;
struct MotionStudy;
}

namespace core {

namespace electronics {
struct KeptSchematic;
}

namespace cam {
struct Job;
}

/** When a feature is built (R-PRM-012): only while a yes/no parameter has a value. */
struct Condition {
    std::string parameter; ///< The ID of the yes/no parameter.
    bool value = true;     ///< Built while it is yes, or while it is no.

    bool operator==(const Condition &) const = default;
};

/**
 * One step in the making of a part (M-FEAT-1). The type may be one that only a newer HackCAD knows; such a feature is
 * kept, but has no shape.
 */
struct Feature {
    std::string id;            ///< Type and number, such as `extrude-1`.
    std::string type;          ///< Such as `extrude`.
    std::string name;          ///< What people see, such as `Extrude 1`.
    json::Object params;       ///< The settings, unknown ones included. Lengths in mm.
    json::Object unknown = {}; ///< Fields that this HackCAD does not know, as they were read.
    /**
     * The settings that a formula gives, by name: `{"formula": "rail_len", "typed": "mm"}`. Their value in `params` is the
     * last one that a body could have; the formula decides (R-PRM-003 C7).
     */
    json::Object formulas = {};
    /**
     * How far its sizes may be off, by the same names (R-MACH-002): `{"type": "plusMinus", "upper": {"value": 0.05}}`, a value
     * with `formula` and `typed` beside it when a formula gives it. They say something about the made part and never change the model.
     */
    json::Object tolerances = {};
    /** Switched off: kept with all its settings, and passes on what it is given (R-HIST-009 C3). */
    bool suppressed = false;
    /** Built only while it is met; otherwise passed over as if suppressed, with all its settings kept (R-PRM-012 C2, C3). */
    std::optional<Condition> condition = {};
};

/** A value with a name, which formulas use (M-PARAM-1, R-PRM-001). */
struct Parameter {
    std::string id;      ///< Such as `parameter-1`.
    std::string name;    ///< Such as `wall`; unique in its scope, also in other capitals.
    std::string formula; ///< As it was typed, such as `travel + 100`.
    params::Kind kind = params::Kind::number;
    Units typed = Units::mm;        ///< What its plain numbers count in: millimetres, or inches for both inch units.
    std::string scope = "document"; ///< Where the name counts: `document` for the project, or the ID of a part (R-PRM-009).
    std::string group;              ///< Such as `Bin`; empty for none.
    params::Result value = params::Problem{"not worked out", 0}; ///< Worked out from the formula; not in files.
    json::Object unknown = {};      ///< As in Feature.
    std::optional<params::Quantity> last = {}; ///< What it was worth when it last had a value (R-PRM-010 C6).
    /** Whether its part offers it to the project as a setting, such as `rail.length`; its formula then uses the project's names. */
    bool exposed = false;
};

/**
 * A printer profile or a stock that was chosen, with the values it supplies (R-PRM-010 C8). The document keeps a copy, so that it
 * is worth the same on a computer that does not have the profile. Formulas read it; only choosing one again changes it.
 */
struct Source {
    std::string id;   ///< Of the profile or stock that it was copied from.
    std::string name; ///< Such as `Prusa MK4`.
    std::map<std::string, double, std::less<>> values; ///< In mm, by the name after the point, such as `slip`.
    json::Object unknown = {}; ///< As in Feature.
};

/** A thing that can be made (M-PART-1). */
struct Part {
    std::string id; ///< Such as `part-1`.
    std::string name;
    std::vector<std::shared_ptr<const Feature>> features; ///< In the order they were added.
    json::Object unknown = {}; ///< As in Feature.
    std::shared_ptr<const Source> stock = {}; ///< What it is made from; null when none is chosen.
    /**
     * Where the rollback bar stands: how many of the features are built (R-HIST-008 C3). None when it stands at the end; never
     * the number of the features.
     */
    std::optional<std::size_t> marker = {};
    std::shared_ptr<const json::Object> weight = {}; ///< What a member typed of its weight (R-MOT-015): see part_weight.h; null for nothing.
};

/**
 * The whole content of a document. Parts and features are never changed, only replaced, so a changed model shares
 * everything else with the one before, and any thread may read it.
 */
struct Model {
    std::map<std::string, std::uint64_t> last_numbers; ///< The last number given out for each sort of ID.
    std::vector<std::shared_ptr<const Part>> parts;    ///< In the order they were added.
    Units units = Units::mm;            ///< What lengths are shown in. They are always kept in mm.
    std::string type = "print3d";       ///< The project type (R-TYPE-002), also one that this computer does not have.
    std::string based_on = "print3d";   ///< The built-in type that one was made from; the same for a built-in type.
    std::vector<std::string> tool_sets; ///< IDs of those that were added to the type, also ones not on this computer.
    std::vector<std::shared_ptr<const Parameter>> parameters; ///< In their order (R-PRM-001 C9).
    json::Object unknown = {}; ///< As in Feature.
    std::shared_ptr<const Source> printer = {}; ///< The chosen one; null when there is none.
    std::shared_ptr<const Source> machine = {}; ///< The machine that parts of a machining project are made on (R-FEAT-023 C6); null for none.
    /** The shapes that came from files, as text, by their SHA-256 (R-XCH-006 C4). A feature `import` names the one it needs. */
    std::map<std::string, std::shared_ptr<const std::string>, std::less<>> geometry = {};
    /** The copies of the library parts that it uses, as their files were, by ID (R-LIB-001 C6): `library/<ID>.json` in the file. */
    std::map<std::string, std::shared_ptr<const std::string>, std::less<>> library = {};
    /** The drawing sheets, in the order they were made (M-DRW-1). */
    std::vector<std::shared_ptr<const drawing::Sheet>> sheets = {};
    /** The netlist of an electronics project (A-ELEC-1 K1); null until the first layout or part makes one (R-ELEC-001 C1). */
    std::shared_ptr<const electronics::Netlist> netlist = {};
    /** The style and the places of the symbols in the schematic (R-ELEC-046), of core/electronics/schematic_kept.h; null for American symbols where HackCAD puts them. */
    std::shared_ptr<const electronics::KeptSchematic> schematic = {};
    /** The layouts of the circuit, in the order they were made (M-ELEC-2). */
    std::vector<std::shared_ptr<const electronics::Layout>> layouts = {};
    /**
     * The slot map of a print (R-PRT-004, R-PRT-005): `filaments` and `bodies`, as `print_setup` in the schema has them and
     * core/print/slots.h reads them; null when nobody chose a slot, a filament or a quantity.
     */
    std::shared_ptr<const json::Object> print = {};
    std::shared_ptr<const Source> stock = {}; ///< The project's own, which new parts are made from (R-WOOD-002 C2); null for none.
    std::shared_ptr<const Source> next_stock = {}; ///< What new parts are made from instead (R-WOOD-002 C6); null for that of the project.
    std::shared_ptr<const Source> laid_stock = {}; ///< The sheet or board that lies at the origin and is no part (R-WOOD-002 C7); null for none.
    /** The table of variants (R-PRM-014): `variant_table` in the schema, read by core/params/variants.h; null when there is none. */
    std::shared_ptr<const json::Object> variants = {};
    std::vector<std::string> build_order = {}; ///< The bodies in the order somebody gave them (R-WOOD-012 C3); empty for the one worked out.
    /** What a member set for cutting (M-DOC-1): `cut_list_kept` in the schema, read by core/stock/cut_list.h; null when nobody did. */
    std::shared_ptr<const json::Object> cut_list = {};
    /** What a member chose for the printed plans: `plan_set_kept` in the schema, read by core/plans/choice.h; null when nobody did. */
    std::shared_ptr<const json::Object> plan_set = {};
    /** The faces that are marked as machined or as datums (R-MACH-006, R-DRW-011): `face_mark` in the schema, read by core/marks/face_marks.h; null for none. */
    std::shared_ptr<const json::Array> face_marks = {};
    std::vector<std::shared_ptr<const cam::Job>> jobs = {}; ///< The machining jobs, in the order they were made (M-CAM-2).
    /** The placed parts and sub-assemblies, in the order they were placed (M-ASM-1), and the sub-assemblies; core/assembly/instances.h reads them. */
    std::vector<std::shared_ptr<const assembly::Instance>> instances = {};
    std::vector<std::shared_ptr<const assembly::SubAssembly>> assemblies = {};
    std::vector<std::shared_ptr<const assembly::Mate>> mates = {}; ///< The joints of the assembly, in the order they were made (M-ASM-2); core/assembly/mate.h.
    std::vector<std::shared_ptr<const assembly::MotionLink>> links = {};  ///< Joints that go together (R-MOT-001); core/assembly/motion_link.h.
    std::vector<std::shared_ptr<const assembly::MotorDrive>> drives = {}; ///< The motors that drive joints (R-MOT-002).
    std::vector<std::shared_ptr<const assembly::MotionStudy>> studies = {}; ///< What was asked of the motion, without results (R-MOT-008 C4); core/assembly/motion_study.h.
    std::vector<std::shared_ptr<const assembly::Placing>> placings = {}; ///< What holds placed parts beside joints (R-ASM-011); core/assembly/placing.h
};

/** A part, a feature, a parameter, a sheet, a job, the netlist, a layout, an instance, a sub-assembly, a joint of the assembly or one of the settings `units`, `type`, `toolSets`, `printer`, `print`, `stock`, `nextStock`,
 * `laidStock`, `variants`, `buildOrder`, `cutList`, `schematic`, `planSet` and `faceMarks`, as events name them. */
struct Entity {
    std::string kind; ///< `part`, `feature`, `parameter`, `sheet`, `job`, `netlist`, `layout`, `instance`, `assembly`, `mate`, `placing`, `link`, `drive`, `study` or `setting`.
    std::string id;

    /** Same kind and same ID. */
    bool operator==(const Entity &) const = default;
};

/** What is different between two models. */
struct Changes {
    std::vector<Entity> added, changed, removed;
};

/**
 * Compares two models, of which one came from the other. A part counts as changed when its own name or stock does, not
 * when one of its features does.
 */
Changes compare(const Model &before, const Model &after);

/** The model as JSON, without its units, type and tool sets, which `manifest.json` has. */
json::Value to_json(const Model &model);

/** A printer or a stock as JSON: `source` in the schema. */
json::Value source_to_json(const Source &source);

/** Reads a printer or a stock that fits `source` in the schema. */
std::shared_ptr<const Source> read_source(const json::Value &value);

/** Reads what to_json() gave. Keeps the fields it does not know, and refuses known ones that it cannot use. */
std::variant<Model, Refusal> from_json(const json::Value &document);

/** How the model shows lengths. */
Display display_of(const Model &model);

/** What trees show of the model: `outline` in the schema, without the name of the project. */
json::Object outline_of(const Model &model);

/** The text of `document.json`; equal models give equal text. */
std::string write(const Model &model);

/** Reads that text. */
std::variant<Model, Refusal> read(std::string_view text);

} // namespace core
