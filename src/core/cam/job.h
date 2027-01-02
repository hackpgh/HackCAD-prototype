/**
 * @file
 * A machining job as the document keeps it (M-CAM-2, R-CAM-001): the machine it is for, the body it cuts, the blank, the work zero and
 * the setups with their operations. Never a toolpath or the result of a simulation: those are worked out from it (R-CAM-001 C5).
 */
#pragma once

#include "core/cam/bit.h"
#include "core/cam/height_map.h"
#include "core/cam/workholding.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/model.h"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::cam {

/** The machine of a job: only its ID and name, so that a job says what it was made for when the profile is gone (R-CAM-001 C6). */
struct MachineRef {
    std::string id;
    std::string name;
};

/** What lies on the machine (R-CAM-002 C1). */
struct Blank {
    /** `margin`: the box of the body and a margin; `item`: a piece of a stock from the library; `body`: another body. */
    std::string kind = "margin";
    double margin = 0;                        ///< On all four sides in X and Y, in mm.
    std::shared_ptr<const Source> item = {};  ///< The stock of an `item`.
    double along_x = 0, along_y = 0;          ///< The size of the piece of an `item`, in mm.
    std::string body = {};                    ///< Of a `body`.
    json::Object unknown = {};                ///< Fields that this HackCAD does not know, as they were read.
};

/** Where all measures of the machine start (R-CAM-003 C1). */
struct Zero {
    bool top = true;                   ///< Of the blank as it lies on the machine; otherwise its underside.
    std::string place = "front_left";  ///< A corner, the middle of an edge or `center`, as `zero_place` in the schema.
    /** A picked point instead, in mm from the left front lower corner of the blank as the model lies. */
    std::optional<kernel::Vec3> at = {};
    json::Object unknown = {};
};

/** A hole for a registration pin, in mm from the zero of its setup. */
struct Pin {
    double x = 0, y = 0;
    double diameter = 0;
};

/** One operation: what is cut, with which bit, and how (R-CAM-001 C2). */
struct Operation {
    std::string id;       ///< Such as `operation-3`.
    std::string name;
    std::string type;     ///< `operation_type` in the schema.
    json::Array geometry; ///< The faces and edges it cuts by their names, as `operation_geometry` in the schema.
    std::string tool;     ///< The ID of a tool; empty while none is chosen.
    json::Object settings; ///< Depths in mm and the other fields of `operation_settings` in the schema; one that is missing is not set.
    json::Object need = {}; ///< What the cut asks of its bit, as `cam_need` in the schema (R-CAM-006 C1).
    bool on = true;
    json::Object unknown = {};
};

/** One way that the blank lies on the machine. */
struct Setup {
    std::string id;           ///< Such as `setup-1`.
    std::string name;         ///< `A`, `B` and so on, or what a member called it.
    std::string flip = "none"; ///< How the blank is turned over from how the model lies: `none`, or around `x` or `y`.
    std::vector<Pin> pins = {};
    std::vector<Operation> operations = {}; ///< In the order they are cut.
    Workholding holding = {};
    HeightMap height_map = {}; ///< Of the copper, for its isolations (R-CAM-037).
    json::Object unknown = {};
};

/** A bit of a job with its number (R-CAM-008 C7). Numbers stay as they are until somebody asks for new ones, so there can be gaps. */
struct Tool {
    int number = 1;
    std::string id;            ///< Of the bit in the library.
    std::optional<Bit> bit = {}; ///< As it was when it was chosen; nothing when only its ID was given.
};

/** A job. */
struct Job {
    std::string id; ///< Such as `job-1`.
    std::string name;
    MachineRef machine;
    std::string body; ///< The ID of the body that is cut.
    Blank blank;
    Zero zero;
    std::vector<Setup> setups; ///< In the order they are cut; at least one.
    std::string material = {}; ///< One of MATERIALS; empty to go by the stock.
    std::vector<Tool> tools = {}; ///< The bits that its operations use, each once, by number.
    std::string board_revision = {}; ///< Of a board of the project: the state that it was made for, by project_board.h (R-ELEC-016 C8).
    double board_thickness = 0;      ///< And how thick it was then, in mm; 0 when nobody knows.
    std::vector<std::string> board_changes = {}; ///< What the last Update job changed by itself, for a member to read (R-CAM-038 C4).
    json::Object unknown = {};

    bool operator==(const Job &other) const;
};

/** The parts of a job as the document writes them: `cam_job` in the schema, and `blank`, `work_zero`, `operation` and `cam_setup` in it. */
json::Value to_json(const Blank &blank);
json::Value to_json(const Zero &zero);
json::Value to_json(const Pin &pin);
json::Value to_json(const Operation &operation);
json::Value to_json(const Setup &setup);
json::Value to_json(const Tool &tool);
json::Value to_json(const Job &job);

/** Read what to_json() gave, which the schema has checked already. */
Blank blank_of(const json::Value &value);
Zero zero_of(const json::Value &value);
Pin pin_of(const json::Value &value);
Operation operation_of(const json::Value &value);
Tool tool_of(const json::Value &value);
Job job_of(const json::Value &value);

/** The bit of a job with an ID, or null. */
const Tool *tool_in(const Job &job, std::string_view id);

/** The same to change it; a bit that the job does not have yet gets the number after the highest. */
Tool &tool_for(Job &job, const std::string &id);

/** Drops the bits that no operation uses and numbers a new one after the highest, so that the others keep theirs. */
void sort_out_tools(Job &job);

/** Numbers the bits from 1 without gaps, in the order that the operations use them first (R-CAM-008 C7). */
void renumber_tools(Job &job);

/** What says that numbers are missing, such as `Tool numbers skip from T4 to T6`; empty when none is. */
std::string gap_text(const Job &job);

/** The name of the setup with a place in a job: `A` for the first, `AA` after `Z`. */
std::string setup_name(std::size_t place);

} // namespace core::cam
