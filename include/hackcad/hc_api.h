/**
 * @file
 * The C interface of the HackCAD core: the only header a shell may include (A-API-1).
 *
 * Every function starts with `hc_`, has C linkage and uses C types only. Texts are UTF-8 and end with a zero. Lengths
 * are in millimetres and angles in degrees. Call all functions for one context from one thread.
 *
 * The bodies of the model are computed on a thread of the core's own. No function waits for it, except hc_wait_rebuild()
 * and, for at most a tenth of a second, commands about a face or an edge. What a rebuild made is taken over by
 * hc_poll_events() and hc_wait_rebuild() only: between two calls of those, meshes and measures stay as they are.
 *
 * Commands, events and the views of hc_query() are JSON. The file `hc_schema.json` beside this one describes them all.
 */
#ifndef HACKCAD_HC_API_H
#define HACKCAD_HC_API_H

#include <stddef.h>
#include <stdint.h>

#include "hc_library.h"

#ifdef __cplusplus
extern "C" {
#endif

/** The project types and tool sets: the built-in ones and those of a space. Nothing in it changes. */
typedef struct hc_profiles hc_profiles;

/** Whether the project is saved, and what is known of its recovery copies. */
typedef struct hc_save_state {
    int unsaved;         /**< 1 when the project differs from its file, or from a new one when it has no file. */
    int64_t copy_time;   /**< When the last recovery copy was made, as from an hc_clock; 0 when there is none. */
    const char *problem; /**< Why recovery data could not be written, to go behind "Can't autosave:"; or null. */
    const char *path;    /**< The project file; null when the project was never saved. */
} hc_save_state;

/** How a project came back after a crash. */
typedef struct hc_restored {
    size_t left_out;     /**< The changes at the end that could not be replayed. */
    int64_t last_change; /**< When the last change was made that could, as from an hc_clock. */
} hc_restored;

/** The type of a project, and how it shows lengths. */
typedef struct hc_project {
    const char *type;      /**< The ID of its type, also when that type is not on this computer. */
    const char *used_type; /**< The type to open it as: the same, or the built-in one it was made from. */
    const char *units;     /**< `mm`, `in_fractions` or `in_decimals`. */
    const char *precision; /**< The smallest step that is shown: `0.01`, `0.001` or `1/32`. */
} hc_project;

/** What a new project starts with. */
typedef struct hc_start {
    const char *type;             /**< The ID of its type. */
    const char *units;            /**< `mm`, `in_fractions` or `in_decimals`; null for those of the type. */
    const char *name;             /**< What it is called until it has a file; may be null. */
    const char *const *tool_sets; /**< The IDs of those to add to the type, in the order to show them. */
    size_t tool_set_count;        /**< How many there are. */
} hc_start;

/** A face of a body. */
typedef struct hc_face {
    double area; /**< In square millimetres. */
    int flat;    /**< 1 when it lies in a plane. */
} hc_face;

/** A length as people see it. */
typedef struct hc_length {
    const char *text;  /**< In the units of the project, without the unit, such as `1 3/8`. */
    const char *other; /**< In the other system with its unit, such as `25 mm`, for when the pointer rests on it. */
    int rounded;       /**< 1 when the length has more places than `text`. Never write `text` back then. */
} hc_length;

/** Gives milliseconds since the start of 1970, UTC. */
typedef int64_t (*hc_clock)(void *user);

/** The app's name in UTF-8. The text lives as long as the program; do not free it. */
const char *hc_app_name(void);

/**
 * The messages that answers can carry instead of a sentence (R-APP-027 C2), as JSON in UTF-8:
 * {"messages": [{"id": "bodies exported", "one": "Exported {count} body", "other": "Exported {count} bodies"}, …]}.
 * The English, with {name} for each value, is the source of the translations. The text lives as long as the program.
 */
const char *hc_messages(void);

/** Why the last call on this thread that failed did so, in UTF-8. Valid until the next call that fails. */
const char *hc_last_error(void);

/** The version of commands and events, the `schema` field in each of them. */
int hc_schema_version(void);

/** A context with a new, empty document, or null when there is no memory. Free it with hc_destroy(). */
hc_context *hc_create(void);

/** Frees a context; null does nothing. Meshes already fetched stay valid. */
void hc_destroy(hc_context *context);

/**
 * Puts a new, empty document in the place of the one that is open, if any. Like hc_open() and hc_close(), it does not
 * ask about unsaved changes, and it drops the events and the undo steps of the document before.
 */
hc_status hc_new(hc_context *context);

/**
 * Reads the project types: the built-in ones, and then the files in the folder `profiles` of a space's shared folder,
 * which can change them and add more. A faulty file is ignored and reported. Takes at most two seconds, after which the
 * built-in types are used alone. Belongs to no context and can be called on any thread.
 * @param space_folder null or empty when there is none
 * @return null when there is no memory. Free it with hc_free_profiles()
 */
hc_profiles *hc_load_profiles(const char *space_folder);

/** The project types and tool sets as JSON: `profiles` in the schema. The text lives as long as the profiles. */
const char *hc_profiles_text(const hc_profiles *profiles);

/** Frees profiles; null does nothing. */
void hc_free_profiles(hc_profiles *profiles);

/**
 * hc_new() for a project of a type. The project remembers the type, and the built-in type that was made from.
 * @param profiles null for the built-in types
 * @param type the ID of the type; HC_NOT_FOUND when the profiles have none
 * @param units `mm`, `in_fractions` or `in_decimals`; null for those of the type
 */
hc_status hc_new_of_type(hc_context *context, const hc_profiles *profiles, const char *type, const char *units);

/**
 * hc_new_of_type() with a name and tool sets. The name is kept with the recovery data, so that it comes back after a
 * crash, and goes when the project gets a file, which then names it.
 * @return HC_NOT_FOUND when the profiles have no such type or tool set
 */
hc_status hc_new_project(hc_context *context, const hc_profiles *profiles, const hc_start *start);

/**
 * hc_new_project() built from a template or a built-in sample (R-APP-015 C4, R-LIB-011 C5): its part and its steps, its sizes as
 * settings in the project's units. The project has no file and no undo; the template stays as it is.
 * @param starter the ID of a template, such as `box`, or of a built-in sample; HC_NOT_FOUND when there is none
 */
hc_status hc_new_from_starter(hc_context *context, const hc_profiles *profiles, const hc_start *start, const char *starter);

/**
 * Opens a sample project as a new project without a file, called `name` (R-LIB-011 C5): saving asks where, so the sample is never
 * written. A file that can't be opened is refused as hc_open() refuses it.
 */
hc_status hc_new_from_sample(hc_context *context, const char *path, const char *name);

/**
 * Gives the name of the project, its tool sets, and its parts with their features, as JSON: `outline` in the schema.
 * @param outline receives the text, or null when the call fails. It belongs to the context until the next call
 */
hc_status hc_get_outline(hc_context *context, const char **outline);

/**
 * Says what type the project has and what it shows lengths in. The commands `set_type` and
 * `set_units` change that.
 * @param profiles where the type is looked for; null for the built-in types
 * @param project receives the answer. Its texts belong to the context and last until the next call of this function
 */
hc_status hc_get_project(hc_context *context, const hc_profiles *profiles, hc_project *project);

/**
 * Reads a view of the open document. Nothing changes by it: no command is logged, no event is queued and the revision
 * stays. The views:
 * - `project`: what hc_get_project() gives without profiles, with the name of the project and its tool sets.
 * - `outline`: what hc_get_outline() gives.
 * - `parameters`: the parameters with their values and what uses them.
 * - `expression`: what a formula that somebody is typing comes to.
 * - `sketch`: a sketch with the plane it lies on now, or that it lost its face, and its patterns (R-SKT-014).
 * - `sketch_face`: whether a sketch can start on a face, and the planes to offer when it cannot.
 * - `sketch_rules`: the rules of a sketch as sentences, with the names and the state of what is drawn and
 *   what is still free of it.
 * - `sketch_dimension`: the dimension that the Dimension tool would make for what somebody points at, or what to point at.
 * - `sketch_corners`: the corners and groups of the closed shape of a line, and whether a size of a group would fit.
 * - `sketch_polygon`: the number of sides, the width and the angle of the polygon that selected entities belong to (R-SKT-052,
 *   R-SKT-058).
 * - `sketch_fits`: the rules that can be given to some shapes and points, the likeliest first.
 * - `sketch_rule`: what a rule would move, or why it cannot be given.
 * - `sketch_projection`: what an edge or a face of a body becomes in a sketch.
 * - `sketch_clash`: which rules a new one fights with, and the first way out; `more` when there may be others.
 * - `sketch_clash_ways`: the same with all the ways out. In a large sketch that takes seconds: read it with hc_query_apart().
 * - `rebuild`: how each step of the model on the screen stands: built, failed and why, or waiting for one that failed.
 * - `part_shapes`: what a library part looks like from the top, the front and the side, for a sketch, or why it has no shape
 *   from there. It builds the part, which can take a second: read it with hc_query_apart().
 * - `step_shapes`: the shape of a part after each of its steps, also those after the rollback bar, with the faces each step made
 *   or changed, for the pictures of the timeline. It builds what is not built yet: read it with hc_query_apart().
 * - `imports`: the bodies that came from files, and which of them are references.
 * - `export`: the bodies that can be exported, and how exact the qualities `draft`, `normal` and `fine` are.
 * - `measure`: the size of a picked face, edge or corner, and for two picks the distance, the nearest points, the distance
 *   between centres or axes and the angle, worked out on the exact shapes.
 * - `tutorials`: the built-in tutorials, one for each project type (R-APP-022).
 * - `tutorial`: how far the project is with one of them, and what to do next (R-APP-021).
 * - `stock`: the lumber and sheet goods of the project, with their sizes.
 * - `stock_cuts`: the parts cut from a stock, with their finished size and the way their grain runs.
 * - `plan_set`: the sheets that printed plans can have, and the pages of those chosen, drawn in mm on paper (R-WOOD-019). Can be read apart.
 * - `jobs`: the machining jobs with their setups and operations, whether the machine reaches the blank, and what stands in the way of a
 *   simulation and of posting (R-CAM-001). Can be read apart.
 * - `job_plan`: a machining job worked out before it is made: the blank, its size and where the zero lies. Can be read apart.
 * - `board_import`: what the files of the layers of a board hold, before import_board makes it (R-CAM-035). Can be read apart.
 * - `board_milling`: how wide the isolations of a job cut, the gaps that are too narrow for them and what gets into those. Can be read apart.
 * - `height_map`: the grid of a setup with the heights measured on its copper, and the file for a probe (R-CAM-037). Can be read apart.
 * - `mill_board`: what keeps a board of the project from being milled, its job and the gaps its bit cannot cut (R-ELEC-016). Can be read apart.
 * - `toolpaths`: where the bit goes in each operation of a job, how long that takes, and what the bit does not reach (R-CAM-009 to
 *   R-CAM-012). It is worked out from the shapes, which can take a second: read it with hc_query_apart().
 * - `setup_turn`: how the blank is turned before a setup, as words and pictures, and whether its pins stand in their holes (R-CAM-017,
 *   R-CAM-018). Can be read apart.
 * - `side_export`: one side of a job as the text of a DXF or SVG file with a layer for every depth (R-CAM-019). Can be read apart.
 * - `cut_list`: the parts that are cut, below their stock, equal ones in one row (R-WOOD-016). Can be read apart, as the next three.
 * - `cut_list_csv`: the same as the text of a CSV file.
 * - `parts_list`: everything that is made or bought, with how many are needed as they are placed. Can be read apart.
 * - `parts_list_csv`: the same as the text of a CSV file. Can be read apart.
 * - `lumber_order`: what to buy of each stock: board feet, pieces, lengths or sheets.
 * - `sheet_layout`: the parts laid out on sheets for a table saw. With many parts it takes a second or two: read it with
 *   hc_query_apart().
 * - `glue_ups`: the panels glued up from boards, each with the width of every board and the way its rings lie.
 * - `glue_up_preview`: such a panel worked out before it is made. Can be read apart.
 * - `cabinets`: the cabinets with their panels, their drawers and the slides of those.
 * - `cabinet_preview`: a cabinet or its drawers worked out before they are made, or why they cannot be made. Can be read apart.
 * - `joints`: the joints of woodworking with the parts that got longer by them and the dowels and screws they need.
 * - `test_fit`: the gaps and overlaps between the parts, the largest first. Can be read apart.
 * - `interface`: the interface sketch of a joint, the two parts, the clearances of the fits and the settings of shape and cut.
 * - `mates`: the joints of the assembly with what their free movements stand at, their limits, and what is wrong with them.
 * - `mate_pick`: what a picked face, edge or corner is good for as one side of a joint, with its lasting name.
 * - `mate_preview`: where parts would go if a joint or a constraint were made or changed, or parts were moved; the document stays. Can be read apart.
 * - `placements`: the constraints that position parts, in words, and which parts are placed, partly placed or free with the directions
 *   that they can still move in.
 * - `links`: the links between joints with their ratio, what the firmware of a machine is told, and what is wrong with them; and the
 *   motors on joints with their speed.
 * - `link_preview`: a link as it would be if it were made or changed, or why it cannot be; the document stays.
 * - `gear_plan`: the pair of gears that a ratio gives, or why there is none and what fits instead; the document stays. Can be read apart.
 * - `belt_plan`: the belt between pulleys as it would be, or why none goes round them; the document stays. Can be read apart.
 * - `snap_plan`: where a motor would stand at the end of a rail, or why it cannot; the document stays. Can be read apart.
 * - `snap_ends`: the ends of the rails that stand in the assembly, and the motors that `snap_motor` can set there.
 * - `lift_checks`: whether the springs of each mechanism fit the weight that it lifts, in words, with what was counted. Can be read apart.
 * - `mesh_check`: whether the teeth of a pair run free over a full turn. Can be read apart.
 * - `drive_preview`: where the parts come when a joint is driven to a value; the document stays. Can be read apart.
 * - `mate_upkeep`: whether joints have to follow changed shapes, and which loose parts touch another one. It builds what is not built
 *   yet: read it with hc_query_apart().
 * - `mate_offers`: the places that a library part may take on the placed part that it is dropped on, the best first. Can be read apart.
 * - `build_order`: the parts in the order they go together, and how far apart each lies in the exploded view; with `of` the placed parts
 *   and sub-assemblies of the assembly. Can be read apart.
 * - `interference`: which bodies share volume, which of those are meant to, and how close the others come. It takes seconds with
 *   hundreds of parts: read it with hc_query_apart().
 * - `interference_key`: a text that changes when a result of `interference` is out of date. It asks for no shape.
 * - `studies`: the motion studies as they are stored, the movements that can be plotted and the joints with a motor.
 * - `study_key`: a text that changes when a result of a motion study is out of date. It asks for no shape.
 * - `motion_study`: runs a motion study: where the parts stand in each frame, the curves, and where a movement ended; the document stays. Read it with
 *   hc_query_apart().
 * - `motion_collisions`: what hits what during a motion study, and what comes close. It takes seconds to minutes: read it with hc_query_apart().
 * - `button_presses`: whether the caps of a case reach their switches. It measures shapes: read it with hc_query_apart().
 * - `modules`: the boards that are placed as parts, with their holes, their size and their ports.
 * - `design_check`: the room around the modules and whether a hole lies in front of each of their ports. It cuts shapes: read it apart.
 * - `mounting_plate_preview`, `reference_board_preview`: the plate or the board before it is made, or why it cannot be. Can be read apart.
 * - `reference_board_photo`: the photo that a board was traced on, when the project keeps it.
 * - `board_enclosure_preview`: the boards that can go into a case, and the case before it is made, or why it cannot be. Can be read apart.
 * - `board_cutouts_preview`: the boards with controls or ports, and the openings for them in a part before they are cut, with what was measured. Can be read apart.
 * - `board_case`: the outline of the case around a milled board, the openings that a part can take its place from, and the parts tied to one. Can be read apart.
 * - `case_upkeep`: whether parts on boards and openings in the case have to follow each other. Can be read apart.
 * - `turning`: the profile of a turned part: its diameters, and what is wrong with it.
 * - `turning_template`: the drawing of a turned part at full size, in pages. Can be read apart.
 * - `joint_preview`: a joint worked out before it is made: what it would change, and why it cannot be made. Can be read apart.
 * - `sheets`: the drawing sheets of the project, with their parts.
 * - `sheet_plan`: the sheet that New sheet would make: its paper, scale and views, or why it cannot be made. It builds what is not
 *   built yet and may find hidden lines: read it with hc_query_apart().
 * - `sheet`: a drawing sheet with the lines of its views on paper, its title block and the styles of its lines. It finds hidden
 *   lines, which in a large part takes seconds: read it with hc_query_apart().
 *
 * `sketch_face`, `sketch_projection`, `repair` and `measure` give HC_BUSY while a rebuild runs, and when the body they name has another shape
 * than the one that was taken over last, or while a rebuild that hc_execute_later() left waits. They do not wait, because a window asks
 * them while the pointer moves.
 *
 * In the schema, `query:<view>` is what a view takes and `view:<view>` what it gives. A new view does not change the
 * version of the schema; another shape of a view that was there before does.
 * @param view HC_NOT_FOUND when there is no such view
 * @param arguments a JSON object, `{}` when there are none; HC_BAD_ARGUMENT when the view does not accept them
 * @param result receives the JSON, or null when the call fails. It belongs to the context until the next call
 */
hc_status hc_query(hc_context *context, const char *view, const char *arguments, const char **result);

/** A view that is read beside the window: what it needs of the document, copied, and then its answer. */
typedef struct hc_apart hc_apart;

/**
 * Takes what a view needs of the document as it is now, so that hc_read_apart() can read it on another thread while the
 * context goes on. Only `sketch_clash`, `sketch_clash_ways`, `step_shapes`, `sheet_plan`, `sheet`, `variant_shapes`, `part_template`, `turning_template` and `part_shapes` can be read so. Errors are those of hc_query().
 * @param apart receives the view to read, or null when the call fails; free it with hc_free_apart()
 */
hc_status hc_query_apart(hc_context *context, const char *view, const char *arguments, hc_apart **apart);

/** Asked by hc_read_apart() as often as it can; not 0 when the answer is no longer wanted. */
typedef int (*hc_stop)(void *user);

/**
 * Reads a view that hc_query_apart() took, on the calling thread, which may be any. It does not touch the context, which may
 * change or be destroyed meanwhile; one hc_apart is read by one thread at a time. hc_last_error() of that thread has the reason
 * when it fails.
 * @param stop may be null; when it says so, the reading ends early with HC_STOPPED
 * @param result receives the JSON that hc_query() would have given then, or null when the call fails. It belongs to `apart`
 */
hc_status hc_read_apart(hc_apart *apart, hc_stop stop, void *user, const char **result);

/** Frees what hc_query_apart() took; null does nothing. */
void hc_free_apart(hc_apart *apart);

/**
 * Writes a length for people.
 * @param length in millimetres
 * @param shown receives the texts. They belong to the context and last until the next call of this function
 */
hc_status hc_show_length(hc_context *context, double length, hc_length *shown);

/**
 * Reads a length that somebody typed, such as `2.5 cm`, `0,75"`, `1-3/8` or `1'`. A number without a unit is in the units
 * of the project. For a text that is no length the status is HC_BAD_LENGTH, and for a formula HC_FORMULA; hc_last_error()
 * quotes what cannot be read.
 * @param length receives millimetres, and stays as it is when the call fails
 */
hc_status hc_read_length(hc_context *context, const char *text, double *length);

/**
 * Opens a `.hackcad` file, in the place of the document that is open, if any. When it fails, that one stays.
 * There is nothing to undo afterwards. A file of an earlier format is upgraded in memory; hc_save() then keeps a copy of
 * the original beside it. For a file from a newer HackCAD the status is HC_NEWER_FILE.
 */
hc_status hc_open(hc_context *context, const char *path);

/**
 * Opens a file also when a newer HackCAD made it. Ask the user before. What this HackCAD does not know is kept when the
 * file is saved.
 */
hc_status hc_open_newer(hc_context *context, const char *path);

/** The version of the HackCAD that wrote the file of the last HC_NEWER_FILE on this thread, such as `1.2.0`. */
const char *hc_newer_app_version(void);

/**
 * Saves the document to a `.hackcad` file, over an older one. The file is replaced in one step: when that fails, it is
 * as before, and hc_last_error() gives a reason to go behind "Can't save:". What can be undone stays the same. The
 * recovery data is deleted.
 */
hc_status hc_save(hc_context *context, const char *path);

/**
 * Keeps a journal of every change, and a copy every minute, in a folder outside the project, from which hc_restore()
 * brings back what a crash would lose. Call it before the first change; without it nothing is kept. The data goes when
 * the project is saved, closed or replaced by another one, and with hc_destroy().
 * @param folder is made when it is missing; all HackCADs of one user share it
 * @param clock for tests; null for the system's
 * @param user passed on to the clock
 */
hc_status hc_use_recovery(hc_context *context, const char *folder, hc_clock clock, void *user);

/** Lets the core begin a recovery copy when one is due. Call it once a second. It does not wait for the disk. */
hc_status hc_tick(hc_context *context);

/**
 * Says whether the document is saved. It can be different after every call of another function.
 * @param state receives the answer. Its texts belong to the context and last until the next call of this function
 */
hc_status hc_get_save_state(hc_context *context, hc_save_state *state);

/**
 * Lists the projects that were open when a HackCAD stopped without closing them, as JSON: `recoverable` in the schema.
 * Those that are open in a running HackCAD are not in the list.
 * @param projects receives the text, or null when the call fails. It belongs to the context until the next call
 */
hc_status hc_list_recoverable(hc_context *context, const char **projects);

/**
 * Opens a project from the list as it was before the crash, in the place of the document that is open, if any. The changes
 * are unsaved and can be undone. When it fails, the open document and the recovery data stay.
 * @param result receives how complete it is; may be null
 */
hc_status hc_restore(hc_context *context, const char *id, hc_restored *result);

/** Deletes what was kept of a project from the list. */
hc_status hc_discard_recovery(hc_context *context, const char *id);

/** Closes the document. Until hc_new() or hc_open(), calls that need one return HC_NO_DOCUMENT. */
hc_status hc_close(hc_context *context);

/**
 * Runs one command, such as `{"schema":1,"id":"c1","type":"create_part","args":{"name":"Box"}}`.
 *
 * The `id` is the sender's choice and may be used once. A refused command changes nothing, and hc_last_error() names
 * the field. This never waits for the geometry: when a shape may be different, the event `rebuild_started` follows, and
 * `rebuild_ended` when the bodies are ready. A command that names a face or an edge of a body needs them as they are now;
 * it gives HC_BUSY when a rebuild takes longer than a tenth of a second, and when that body has another shape than the
 * one that was taken over last, as its faces may have other numbers.
 * @param revision receives the new revision of the document; may be null
 */
hc_status hc_execute(hc_context *context, const char *command, uint64_t *revision);

/**
 * Runs one command as hc_execute() does, but the rebuild that it calls for waits: until hc_request_rebuild(), the next call that changes
 * the document, or hc_wait_rebuild(). For the moves of a drag, which change the document many times a second: the model is then rebuilt
 * when the pointer rests or the drag ends (R-HIST-016 C3), and every move is drawn at once (C4).
 * @param revision receives the new revision of the document; may be null
 */
hc_status hc_execute_later(hc_context *context, const char *command, uint64_t *revision);

/** Asks for the rebuild that hc_execute_later() left waiting; does nothing when none waits. */
hc_status hc_request_rebuild(hc_context *context);

/** Takes back the last step: a command, or commands that followed each other with the same `group`. */
hc_status hc_undo(hc_context *context, uint64_t *revision);

/** Brings back the step that was undone last. Not possible any more after a new command. */
hc_status hc_redo(hc_context *context, uint64_t *revision);

/**
 * Gives the events since the last call, oldest first, as a JSON array; `[]` when there are none.
 * @param events receives the text, or null when the call fails. It belongs to the context: do not free it, and use it
 * only until the next call of this function or hc_destroy()
 */
hc_status hc_poll_events(hc_context *context, const char **events);

/**
 * Waits until the bodies are those of the document as it is now and takes them over: for scripts, the command line and
 * tests. A window calls hc_poll_events() instead. The events stay for that function.
 * @param milliseconds the longest time to wait; HC_BUSY when it was not enough, and everything stays as it is
 */
hc_status hc_wait_rebuild(hc_context *context, int milliseconds);

/** Told on a thread of the core that hc_poll_events() has news. It must not call the core, only wake its own thread. */
typedef void (*hc_wake)(void *user);

/** Sets who is told of news from a rebuild or a preview; null for nobody. Nobody is told any more after hc_destroy(). */
hc_status hc_on_rebuild(hc_context *context, hc_wake wake, void *user);

/**
 * Makes the mesh of a body as the last rebuild that was taken over left it: while one is running or has failed, that is
 * the last good shape, and the view `rebuild` tells. HC_NO_SHAPE when there was none yet, or the body never had a shape.
 * Every extrude is a body with the ID of its feature, such as `extrude-1`. The mesh for 0.05 mm and 12 degrees is ready
 * made; any other is made now, on the thread of the caller.
 * @param chord the furthest the mesh may be from the true surface, at least 0.0001
 * @param angle the largest angle between neighbouring facets of a round face, from 1 to 90
 * @param mesh receives the mesh, or null when the call fails. Free it with hc_free_mesh()
 */
hc_status hc_fetch_mesh(hc_context *context, const char *body, double chord, double angle, const hc_mesh **mesh);

/**
 * Makes the mesh of a shape that the view `step_shapes` named by its key, on the thread of the caller, which may be any. It needs
 * no context: the shapes are kept for the whole app. HC_NOT_FOUND when the shape is no longer kept; reading the view again
 * makes it once more.
 * @param shape the key, 64 hexadecimal digits
 * @param chord as in hc_fetch_mesh()
 * @param angle as in hc_fetch_mesh()
 * @param mesh receives the mesh, or null when the call fails. Free it with hc_free_mesh()
 */
hc_status hc_fetch_shape_mesh(const char *shape, double chord, double angle, const hc_mesh **mesh);

/**
 * Asks for a ghost of what a command would make (R-FEAT-008): the one step it adds or changes is computed on a thread of the
 * core's own, against the shapes before it, and nothing is kept. The document, its revision and its undo list stay as they are.
 * Returns at once; the event `preview_ready` tells when the ghost can be taken with hc_take_preview(). A newer request drops an
 * older one that is not ready yet. HC_BAD_COMMAND when the core refuses the command, HC_NOTHING_TO_DO when it makes no step that
 * has a shape.
 * @param command as for hc_execute()
 * @param number receives the number of the preview; may be null
 */
hc_status hc_request_preview(hc_context *context, const char *command, uint64_t *number);

/**
 * Takes the ghost that is ready, once; HC_NOT_FOUND when none is.
 * @param result receives JSON as `preview` in hc_schema.json: which step, whether it can be built and why not, and whether the
 * mesh is what it takes away. It belongs to the context and lasts until the next call of this function
 * @param mesh receives the coarse mesh of the ghost, null when the step cannot be built or changes nothing. Free it with
 * hc_free_mesh()
 */
hc_status hc_take_preview(hc_context *context, const char **result, const hc_mesh **mesh);

/** Drops the previews that wait, run or are ready: the tool has ended. */
hc_status hc_cancel_preview(hc_context *context);

/** Measures a face of a body as hc_fetch_mesh() shows it; HC_NOT_FOUND when there is none. Faces are numbered as in hc_mesh. */
hc_status hc_measure_face(hc_context *context, const char *body, uint32_t face, hc_face *measured);

/** Gives the length of an edge of the same in millimetres, numbered as in hc_mesh; HC_NOT_FOUND when there is none. */
hc_status hc_measure_edge(hc_context *context, const char *body, uint32_t edge, double *length);

/**
 * Writes an area for people, with its unit, such as `1,600 mm²`.
 * @param area in square millimetres
 * @param text receives the text. It belongs to the context and lasts until the next call of this function
 */
hc_status hc_show_area(hc_context *context, double area, const char **text);

/** Frees a mesh; null does nothing. */
void hc_free_mesh(const hc_mesh *mesh);

/** Bodies to write as STL files (R-XCH-001 to R-XCH-003) or STEP files (R-XCH-007): their shapes as they were when it was taken, and then their triangles. */
typedef struct hc_export hc_export;

/**
 * Takes the shapes of bodies as the last rebuild left them, for the other functions of an export. Those need no context, work on any
 * thread, one at a time for one hc_export, and change neither the document nor what was taken. A body that a failed step left behind is
 * taken as one that cannot be exported; one that does not exist is left out. HC_BUSY while a rebuild runs, waits or has news.
 * @param request JSON as `export_request` in hc_schema.json: the bodies, or those of some parts, and the quality. With `variant`, the
 * parts of that variant of the project (R-PRM-016), which hc_make_export() builds first; HC_NOT_FOUND when there is no such variant, and
 * HC_BAD_ARGUMENT with the reason when one of its values cannot be used
 * @param taken receives the export, or null when the call fails; free it with hc_free_export()
 */
hc_status hc_take_export(hc_context *context, const char *request, hc_export **taken);

/**
 * Makes the triangles and checks that they close; on the calling thread. For a variant it builds the variant first, through the cache of
 * the rebuild, and a body that fails has the reason of its step.
 * @param stop asked between two bodies, may be null; when it says so, the call ends with HC_STOPPED and nothing changed
 * @param report receives JSON as `export_report`: of each body how many triangles, and the edges that are open or another problem. It
 * belongs to the export until the next call
 */
hc_status hc_make_export(hc_export *taken, hc_stop stop, void *user, const char **report);

/** Gives the triangles of a body to draw them: each flat, with its three sides as lines. Free the mesh with hc_free_mesh(). */
hc_status hc_export_mesh(const hc_export *taken, const char *body, const hc_mesh **mesh);

/**
 * Tells the files that hc_write_export() would write, with their sizes and whether the folder has one of that name; writes nothing. Bodies
 * whose triangles do not close are in no STL file.
 * @param options JSON as `export_options`
 * @param files receives JSON as `export_files`. It belongs to the export until the next call
 */
hc_status hc_plan_export(hc_export *taken, const char *options, const char **files);

/** Told how much of a file is written, from 0 to 1; files count from 0. Not 0 stops the export. */
typedef int (*hc_export_progress)(void *user, size_t file, double done);

/**
 * Writes the files, all or none: after an error or a stop the folder is as it was. HC_BAD_FILE with the reason when a file cannot be
 * written, or is there already and `existing` is `ask`; HC_NO_SHAPE when the kernel cannot make a STEP file of the bodies; HC_STOPPED when
 * `progress` said so.
 * @param options as for hc_plan_export()
 * @param files receives what was written, as hc_plan_export() gives it
 */
hc_status hc_write_export(hc_export *taken, const char *options, hc_export_progress progress, void *user, const char **files);

/** Frees an export; null does nothing. */
void hc_free_export(hc_export *taken);

/** The bodies of a project by how they are made, to write a folder for each process (R-FAB-003). */
typedef struct hc_process_export hc_process_export;

/**
 * Takes the bodies that are made, neither references nor bought ones, as the last rebuild left them, and the wiring if there is any. The
 * other functions need no context and work on any thread, one at a time for one hc_process_export. HC_BUSY while a rebuild runs, waits
 * or has news.
 * @param request JSON as `process_export_request` in hc_schema.json
 * @param taken receives the export, or null when the call fails; free it with hc_free_process_export()
 */
hc_status hc_take_process_export(hc_context *context, const char *request, hc_process_export **taken);

/**
 * Tells every group with its bodies, its files, and why they cannot be written if so; on the calling thread, and it writes nothing.
 * @param stop asked now and then, may be null; when it says so, the call ends with HC_STOPPED
 * @param groups receives JSON as `process_export`. It belongs to the export until the next call
 */
hc_status hc_plan_process_export(hc_process_export *taken, hc_stop stop, void *user, const char **groups);

/**
 * Tells what is on the pages of the plans, which belong to the parts that are cut; the caller draws them as a PDF file.
 * @param plans receives JSON as `view:plan_set`. It belongs to the export until the next call
 */
hc_status hc_process_export_plans(hc_process_export *taken, hc_stop stop, void *user, const char **plans);

/**
 * Gives the PDF file with the plans, which hc_write_process_export() writes beside the cut list. Without it, or with no bytes, the group
 * `cut` has a problem and nothing of it is written.
 */
hc_status hc_give_process_export_plans(hc_process_export *taken, const void *bytes, size_t size);

/**
 * Writes the files of each group into a folder of its own, in a folder with the name of the project. A group that cannot be written does
 * not keep the others from it. Files of the same name are replaced, others stay. HC_BAD_FILE when the folder of the project is there and
 * `existing` is `ask`, and HC_STOPPED when `stop` said so: then nothing was written.
 * @param options JSON as `process_export_options`
 * @param groups receives the files that were written, and the problems, as hc_plan_process_export() gives them
 */
hc_status hc_write_process_export(hc_process_export *taken, const char *options, hc_stop stop, void *user, const char **groups);

/** Frees an export by process; null does nothing. */
void hc_free_process_export(hc_process_export *taken);

/** Cutting profiles (R-XCH-013): where each operation goes in a DXF or SVG file. */
typedef struct hc_cut_profiles hc_cut_profiles;

/**
 * Reads the cutting profiles: the built-in ones, then the files in `cutting` of a space's shared folder; one with the ID of a built-in
 * one takes its place. A faulty file is left out and named with its reason.
 * @param space_folder may be null or empty
 * @return null when there is no memory. Free it with hc_free_cut_profiles()
 */
hc_cut_profiles *hc_load_cut_profiles(const char *space_folder);

/** The profiles as JSON: `cut_profiles` in the schema. The text lives as long as the profiles. */
const char *hc_cut_profiles_text(const hc_cut_profiles *profiles);

/** Frees cutting profiles; null does nothing. */
void hc_free_cut_profiles(hc_cut_profiles *profiles);

/** The contours of a flat face or a sketch, for a DXF or SVG file (R-XCH-010 to R-XCH-012). The model is not changed by any of it. */
typedef struct hc_cutting hc_cutting;

/**
 * Takes the lines of a sketch, or the edges of a flat face as the last rebuild left it, seen from outside, and joins them into contours.
 * The other functions need no context and work on any thread, one at a time for one hc_cutting. HC_NOT_FOUND with the reason for a face
 * that is not flat or a body or sketch that is not there; HC_BUSY while a rebuild runs, waits or has news.
 * @param request JSON as `cutting_request`
 * @param taken receives the contours, or null when the call fails; free them with hc_free_cutting()
 */
hc_status hc_take_cutting(hc_context *context, const char *request, hc_cutting **taken);

/**
 * Checks the contours with the operations and the kerf chosen: closed and open ones, gaps, lines twice or crossing, outlines the kerf
 * cannot cut, and each contour as it would be cut.
 * @param options JSON as `cutting_options`
 * @param report receives JSON as `cutting_report`. It belongs to the contours until the next call
 */
hc_status hc_check_cutting(hc_cutting *taken, const char *options, const char **report);

/** Closes gaps with straight lines, by their `index` in the last report; the contours are then joined again. JSON as `cutting_gaps`. */
hc_status hc_close_cutting_gaps(hc_cutting *taken, const char *gaps);

/**
 * Writes the file, true size in mm with its lower left corner at 0, 0. HC_BAD_COMMAND with the reason when an outline cannot be cut with
 * the kerf, when there are open lines and `openConfirmed` is not true, or when everything is left out; HC_BAD_FILE when it cannot be
 * written, the place unchanged.
 * @param options JSON as `cutting_options`, with `format`, `layers` and `path`
 */
hc_status hc_write_cutting(hc_cutting *taken, const char *options);

/** Frees contours; null does nothing. */
void hc_free_cutting(hc_cutting *taken);

/**
 * Saves the project's circuit as a JSON file for HackBench (R-ELEC-002): `format` "hackcad-circuit", `version` 1, the parts, the nets
 * and the proto-board layouts; an unchanged circuit gives the same bytes. The file is written all or none. HC_NOTHING_TO_DO with a reason
 * that starts with `nothing_to_export` when the netlist has no parts, and then no file is written; HC_BAD_FILE when it cannot be written,
 * the place unchanged.
 * @param path in UTF-8
 */
hc_status hc_export_circuit(hc_context *context, const char *path);

/** The simulation of a job (R-CAM-020, R-CAM-021): every move of its operations cuts a blank of small cells. Nothing of it is in the project. */
typedef struct hc_simulation hc_simulation;

/** Told how much is simulated, from 0 to 1. Not 0 stops it. */
typedef int (*hc_simulation_progress)(void *user, double done);

/**
 * Takes what the simulation of a job needs of the document as it is now. The other functions need no context, which may go on or be
 * destroyed meanwhile, and work on any thread, one at a time for one hc_simulation. HC_NOT_FOUND when there is no such job.
 * @param request JSON as `simulation_request`
 * @param taken receives the simulation, not yet run, or null when the call fails; free it with hc_free_simulation()
 */
hc_status hc_take_simulation(hc_context *context, const char *request, hc_simulation **taken);

/**
 * Works out all toolpaths and simulates every move. One that was stopped, failed or ran out of memory is HC_OK as well, with the outcome
 * `not_simulated` and the reason: it must never count as one without problems.
 * @param progress may be null
 * @param report receives JSON as `simulation_report`. It belongs to the simulation
 */
hc_status hc_run_simulation(hc_simulation *taken, hc_simulation_progress progress, void *user, const char **report);

/**
 * Goes to a moment of the job, in seconds from its start; HC_NOT_FOUND when it was not simulated.
 * @param moment receives JSON as `simulation_moment`, with the tiles of the blank that look different since the last call; the first time
 * all of them. It belongs to the simulation until the next call
 */
hc_status hc_seek_simulation(hc_simulation *taken, double seconds, const char **moment);

/**
 * The triangles of a tile of the blank at that moment, in the coordinates of the model; none where nothing is left. Face 1 is as the
 * blank came, face 2 was cut.
 * @param mesh receives the mesh; free it with hc_free_mesh()
 */
hc_status hc_simulation_tile(hc_simulation *taken, uint32_t tile, hc_mesh **mesh);

/** Frees a simulation; null does nothing. */
void hc_free_simulation(hc_simulation *taken);

/** A job on its way to the files that a machine runs (R-CAM-023 to R-CAM-027). */
typedef struct hc_post hc_post;

/**
 * Takes what the files of a job need of the document as it is now, and a copy of what its simulation proved. hc_run_post() needs neither
 * the context nor the simulation, which may go on or be destroyed meanwhile. HC_NOT_FOUND when there is no such job.
 * @param request JSON as `post_request`; nothing in it leaves out a check
 * @param simulated the last simulation of the job, which nobody uses during the call, or null
 * @param taken receives the job, or null when the call fails; free it with hc_free_post()
 */
hc_status hc_take_post(hc_context *context, const char *request, const hc_simulation *simulated, hc_post **taken);

/**
 * Checks everything anew, writes the files and reads them back; on any thread, one at a time for one hc_post. Only when nothing is in the
 * way, and the request has a `folder`, the files are put there: all of them or none. A job that cannot be posted is HC_OK as well, with
 * the state `blocked` and all reasons; then no file was changed.
 *
 * A file without a reason against it is not a safe one: nobody but the person at the machine knows how the blank lies and is held.
 * @param stop asked now and then, may be null; when it says so, the state is `stopped`
 * @param report receives JSON as `post_report`. It belongs to the job until the next call
 */
hc_status hc_run_post(hc_post *taken, hc_stop stop, void *user, const char **report);

/** Frees a job that was taken; null does nothing. */
void hc_free_post(hc_post *taken);

/** What was read from a STEP, STL, OBJ or 3MF file (R-XCH-006, R-XCH-008), before it is brought into a project. */
typedef struct hc_import hc_import;

/** Told how much is read, from 0 to 1. Not 0 stops the reading. */
typedef int (*hc_import_progress)(void *user, double done);

/**
 * Reads a file; on the calling thread, without a context, changing nothing. The ending of its name says what it is.
 *
 * A damaged STEP file can end the process: the kernel does not check all that it reads. An application calls this in a process of its
 * own, hands the result over with hc_pack_import() and hc_open_import(), and ends that process to stop it at once.
 * @param path in UTF-8
 * @param progress may be null
 * @param import receives what was read, or null when the call fails: HC_BAD_FILE with the reason, or HC_STOPPED when `progress` said so.
 * Free it with hc_free_import()
 */
hc_status hc_read_import(const char *path, hc_import_progress progress, void *user, hc_import **import);

/**
 * Reads a board from KiCad, a `.kicad_pcb` or a STEP file (R-ELEC-020), and the 3D models that it names; otherwise as hc_read_import().
 * The text that hc_pack_import() gives of it is `file` of the commands `link_board` and `reload_board`; the other functions for an
 * import do not take a board.
 * @param path whole, in UTF-8; the project remembers it
 * @param saved when the file was last changed, as `2026-12-31T14:32:05` in the time of the place, or empty
 * @param board receives what was read, or null when the call fails: HC_BAD_FILE with the reason, or HC_STOPPED when `progress` said so.
 * Free it with hc_free_import()
 */
hc_status hc_read_board(const char *path, const char *saved, hc_import_progress progress, void *user, hc_import **board);

/** Gives an import as a text for hc_open_import(). It belongs to the import until the next call. */
hc_status hc_pack_import(hc_import *import, const char **text);

/** Makes an import from the text of hc_pack_import(). Free it with hc_free_import(). */
hc_status hc_open_import(const char *text, hc_import **import);

/** Tells what the file has: JSON as `import_report` in hc_schema.json. It belongs to the import until the next call. */
hc_status hc_report_import(hc_import *import, const char **report);

/**
 * Gives the triangles of all that the file has, to draw them. Free the mesh with hc_free_mesh().
 * @param scale how many mm the number 1 of a mesh file is: `unit` of the report when it has one, otherwise what the member says
 */
hc_status hc_import_mesh(const hc_import *import, double scale, const hc_mesh **mesh);

/**
 * Gives the arguments of the command `import`, which brings the file in.
 * @param as_reference not 0 for a reference, which a mesh always is
 * @param scale as for hc_import_mesh()
 * @param args receives JSON. It belongs to the import until the next call
 */
hc_status hc_import_command(hc_import *import, int as_reference, double scale, const char **args);

/** Frees an import; null does nothing. */
void hc_free_import(hc_import *import);

/** What was read from an SVG or DXF file (R-FEAT-027), before it is put on a face. */
typedef struct hc_drawing hc_drawing;

/**
 * Reads a drawing; on the calling thread, without a context, changing nothing. The ending of its name says what it is.
 * @param path in UTF-8
 * @param drawing receives what was read, or null when the call fails: HC_BAD_FILE with the reason. Free it with hc_free_drawing()
 */
hc_status hc_read_drawing(const char *path, hc_drawing **drawing);

/**
 * Gives what the drawing has. Both texts belong to the drawing.
 * @param kept receives its outlines for `drawing` of the command `add_artwork`
 * @param report receives JSON as `drawing_report` in hc_schema.json
 */
hc_status hc_get_drawing(const hc_drawing *drawing, const char **kept, const char **report);

/**
 * Gives the font that comes with HackCAD, for the list of fonts and for words while they are typed (R-SKT-042 C9). Its bytes are a
 * TrueType file that lives as long as the program.
 * @param size receives how many bytes there are
 */
const unsigned char *hc_built_in_font(size_t *size);

/** Frees a drawing; null does nothing. */
void hc_free_drawing(hc_drawing *drawing);

#ifdef __cplusplus
}
#endif

#endif
