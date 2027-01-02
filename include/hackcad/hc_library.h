/**
 * @file
 * The part of the C interface for what belongs to no context of its own: the printer profiles, the parts library, the space
 * library and the samples, and the types that hc_api.h shares with them. A shell does not include this header: hc_api.h,
 * the only header it includes (A-API-1), includes it. What hc_api.h says about all functions holds here too.
 */
#ifndef HACKCAD_HC_LIBRARY_H
#define HACKCAD_HC_LIBRARY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** How a call ended. */
typedef enum hc_status {
    HC_OK = 0,
    HC_BAD_ARGUMENT = 1,  /**< A null pointer, or a tolerance out of range. */
    HC_BAD_COMMAND = 2,   /**< The command is not JSON, or a field of it cannot be used; nothing changed. */
    HC_NOT_FOUND = 3,     /**< There is no body with that ID. */
    HC_NO_SHAPE = 4,      /**< The geometry could not be computed. */
    HC_INTERNAL = 5,      /**< A fault in HackCAD, or out of memory. */
    HC_NO_DOCUMENT = 6,   /**< The document was closed. */
    HC_NOTHING_TO_DO = 7, /**< There is nothing to undo or redo. */
    HC_BAD_FILE = 8,      /**< The file cannot be read or written, or is not a project. */
    HC_NEWER_FILE = 9,    /**< The file was made by a newer HackCAD; hc_open_newer() opens it. */
    HC_BAD_LENGTH = 10,   /**< The text is not a length. */
    HC_FORMULA = 11,      /**< The text is a formula, which hc_read_length() does not compute. */
    HC_BUSY = 12,         /**< The model is still being rebuilt; nothing changed. Wait for it, or try again. */
    HC_STOPPED = 13       /**< Work that was asked to stop did, without a result. */
} hc_status;

/** The place of one open document and everything that belongs to it. It stays when the document is closed. */
typedef struct hc_context hc_context;

/** Triangles and edge lines of one body. Nothing in it changes until hc_free_mesh(). */
typedef struct hc_mesh {
    size_t point_count;
    const float *positions; /**< x, y, z of each point. */
    const float *normals;   /**< x, y, z of the direction the surface faces there, length 1. */

    size_t triangle_count;
    const uint32_t *triangles;      /**< Three points of each triangle, counter-clockwise seen from outside. */
    const uint32_t *triangle_faces; /**< The face of each triangle, from 1. */

    size_t line_count;
    const uint32_t *line_starts; /**< line_count + 1 numbers: line i goes from point line_starts[i]
                                  to line_starts[i + 1] - 1. */
    const uint32_t *line_edges;  /**< The edge of each line, from 1. */
    const float *line_positions; /**< x, y, z of each point of the lines. */
} hc_mesh;

/** Told how much is read, from 0 to 1. Not 0 stops the reading. */
typedef int (*hc_import_progress)(void *user, double done);

/** The printer profiles: the built-in ones, those of a space and the member's own. Nothing in it changes. */
typedef struct hc_printers hc_printers;

/** The library parts (R-LIB-001): the built-in ones, those of a space and the member's own. Nothing in its parts changes. */
typedef struct hc_library hc_library;

/** The stock library (R-WOOD-001): lumber and sheet goods with their true sizes. Nothing in it changes. */
typedef struct hc_stock hc_stock;

/** The saw profiles (R-WOOD-004 C4). Nothing in them changes. */
typedef struct hc_saw_profiles hc_saw_profiles;

/**
 * Reads the saw profiles: the built-in one, then the files in `saws` of a space's shared folder; one with the ID of a built-in one
 * takes its place. A faulty file is left out and named with its reason. Waits at most two seconds. Belongs to no context and can be
 * called on any thread.
 * @param space_folder may be null or empty
 * @return null when there is no memory. Free it with hc_free_saw_profiles()
 */
hc_saw_profiles *hc_load_saw_profiles(const char *space_folder);

/** The saws as JSON: `saw_profiles` in the schema. The text lives as long as the profiles. */
const char *hc_saw_profiles_text(const hc_saw_profiles *profiles);

/** Frees the profiles; null does nothing. */
void hc_free_saw_profiles(hc_saw_profiles *profiles);

/** The machine profiles (R-CAM-004). Nothing in them changes. */
typedef struct hc_machines hc_machines;

/**
 * Reads the machine profiles: the built-in one, then the files in `machines` of a space's shared folder and those of a member's own
 * folder; one with an ID that is there already takes its place. A faulty file is left out and named with its reason; a machine that
 * lacks a value is there and is not ready. Waits at most two seconds for each folder. Belongs to no context and can be called on any
 * thread.
 * @param space_folder may be null or empty, as `member_folder`
 * @return null when there is no memory. Free it with hc_free_machines()
 */
hc_machines *hc_load_machines(const char *space_folder, const char *member_folder);

/** The machines as JSON: `machines` in the schema. The text lives as long as the profiles. */
const char *hc_machines_text(const hc_machines *machines);

/** Frees the profiles; null does nothing. */
void hc_free_machines(hc_machines *machines);

/**
 * Does one step of setting up a machine (R-CAM-029, R-CAM-030): begins or copies one, takes values, keeps it in the member's folder,
 * writes its air-cut test, takes what somebody measured of it, or shares it with the space. It reads and writes files, so call it on a
 * thread that may wait; it belongs to no context.
 * @param request `machine_setup_request` of the schema
 * @param answer receives `machine_setup`: the machine as it is then, what is still open, and in `refusal` why nothing was done; it lives
 *               until the next call of this function on the thread
 */
hc_status hc_set_up_machine(const char *request, const char **answer);

/** The bits of the tool library (R-CAM-005). Nothing in them changes. */
typedef struct hc_bits hc_bits;

/**
 * Reads the tool library: the starter set that is built in, then the files in the folder `bits` of a space's shared folder and those of
 * the member's own folder; one with an ID that is there already takes its place. The space folder is read on another thread for at most
 * `patienceMs`; while it is away its bits come from the local copy `cache`. Belongs to no context and can be called on any thread.
 * @param reading `stock_reading` in the schema
 * @return null with the reason in hc_last_error() when `reading` is not one. Free it with hc_free_bits()
 */
hc_bits *hc_load_bits(const char *reading);

/** The bits as JSON: `bit_library` in the schema. The text lives as long as the bits. */
const char *hc_bits_text(const hc_bits *bits);

/** Frees the bits; null does nothing. */
void hc_free_bits(hc_bits *bits);

/**
 * Keeps a bit in the library of the member or of the space, or takes it out. Each bit is one file, written whole in one step. Belongs to
 * no context; the folder may be slow.
 * @param change `bit_library_change` in the schema
 * @return HC_BAD_COMMAND, with the reason in hc_last_error(), when it is refused: a size that cannot be right, or a space folder that is
 * away, that cannot be written to or whose changes need an approval that this member cannot give
 */
hc_status hc_change_bit_library(const char *change);

/**
 * Reads the printer profiles (R-PRT-001): the built-in ones, then the files in the folder `printers` of a space's shared folder,
 * then those in `printers` of the member's own folder; a profile with the ID of one before takes its place. A faulty file is
 * ignored and reported, naming the field. Waits at most two seconds for each folder. Belongs to no context and can be called on
 * any thread.
 * @param space_folder, member_folder null or empty when there is none
 * @return null when there is no memory. Free it with hc_free_printers()
 */
hc_printers *hc_load_printers(const char *space_folder, const char *member_folder);

/** The printers as JSON: `printers` in the schema. The text lives as long as the printers. */
const char *hc_printers_text(const hc_printers *printers);

/** Frees printers; null does nothing. */
void hc_free_printers(hc_printers *printers);

/**
 * Reads the library (R-LIB-001, A-LIB-1): the built-in parts, then the files in the folder `library` of a space's shared folder,
 * then those in `library` of the member's own folder. A file that is faulty, too large or holds a part whose ID is already taken
 * is ignored and reported; nothing in a file is run, loaded or followed. Belongs to no context and can be called on any thread.
 * @param space_folder, member_folder null or empty when there is none
 * @return null when there is no memory. Free it with hc_free_library()
 */
hc_library *hc_load_library(const char *space_folder, const char *member_folder);

/**
 * Reads the library with the state of the space library (R-LIB-007, R-LIB-008): as hc_load_library(), the space folder read on
 * another thread for at most `patienceMs` (C4). When it is reached its parts are kept in the local copy `cache`; when it is not,
 * they come from that copy, marked `offline` (C5). The text has `space`: the state, whether the member is its admin, the space's
 * "Ask for approval", the requests the member may see, and for the admin the kept versions. Belongs to no context.
 * @param reading `library_reading` in the schema
 * @return null with the reason in hc_last_error() when `reading` is not one. Free it with hc_free_library()
 */
hc_library *hc_read_library(const char *reading);

/**
 * The parts of the requests of a library that hc_read_library() gave, as a library of their own, for their pictures and
 * details (DLG-LIB-04 E2); a request whose file cannot be read is among its problems.
 * @return null when there is no memory. Free it with hc_free_library()
 */
hc_library *hc_request_library(const hc_library *library);

/**
 * Changes a library (R-LIB-007 C2, C3, R-LIB-008, R-LIB-009, R-LIB-010): saves a part in the member's own library, sends one to the
 * space library, approves, returns or brings back one there, switches "Ask for approval", publishes a template, or suggests a change
 * to a part of the space and, for its owner, takes it over or closes it with a reply. Every file is written whole in one step. Belongs to
 * no context; the folder may be slow.
 * @param change `space_library_change` in the schema
 * @return HC_BAD_COMMAND, with the reason in hc_last_error(), when it is refused: a built-in ID, a part that does not build, a
 * member who is not the admin, a return without a reason, a name another owner uses, a member who does not own the part, a
 * file that cannot be written
 */
hc_status hc_change_space_library(const char *change);

/**
 * What the last hc_change_space_library() of this thread gave (R-LIB-009 C5, R-LIB-010 C3): `space_library_answer` in the schema,
 * the version and the place of a published template, or the file of a suggestion's changed copy that was taken over and the project
 * file written of it to edit it. The text lasts until the next change on this thread.
 */
const char *hc_space_library_answer(void);

/** The parts and the refused files as JSON: `library` in the schema. The text lives as long as the library. */
const char *hc_library_text(const hc_library *library);

/** Frees a library; null does nothing. */
void hc_free_library(hc_library *library);

/**
 * Finds parts (R-LIB-002 C2, C3): those with every word of the text in their name, a size, a tag or their standard, ignoring
 * case, spaces and hyphens; exact names first, then names that start with it, then the others, each with the parts on the
 * shelves shown first. An empty text finds every part. Call it for one library from one thread at a time.
 * @param shelves a JSON array of the IDs of the shelves shown
 * @param found receives a JSON array of the IDs of the parts found, in order; it lives until the next search of the library
 */
hc_status hc_search_library(hc_library *library, const char *text, const char *shelves, const char **found);

/**
 * The settings of a part in one size that people see, with their values: `library_details` in the schema. Call it for one
 * library from one thread at a time.
 * @param size its name, or null or empty for the part as its settings are
 * @param details receives the text; it lives until the next call of this function for the library
 * @return HC_NOT_FOUND when the library has no such part or size; HC_NO_SHAPE when its settings have no value
 */
hc_status hc_library_details(hc_library *library, const char *part, const char *size, const char **details);

/**
 * What is known of a router plate that a member measures (R-LIB-016 C3 to C6): the first measure that is missing, what is wrong,
 * its holes, and once nothing is missing its part file, which `save` of hc_change_space_library() keeps. Needs no library.
 * @param described `measured_plate` of the schema
 * @param answer receives `measured_plate_answer`; it lives until the next call of this function or hc_measured_display() on the thread
 */
hc_status hc_measured_plate(const char *described, const char **answer);

/**
 * What is known of a display that a member measures (R-ELEC-038 C3 to C6): the first reading that is missing, what cannot be, where the
 * middle of the picture is, and once nothing is missing its part file, as for hc_measured_plate().
 * @param described `measured_display` of the schema
 * @param answer receives `measured_display_answer`; it lives until the next call of this function or hc_measured_plate() on the thread
 */
hc_status hc_measured_display(const char *described, const char **answer);

/**
 * What the trace of a board on a photo says (R-ELEC-039 C2 to C5): what is missing or cannot be, and the board in mm as the command
 * `add_reference_board` takes it. Needs no library and no project.
 * @param traced `traced_board` of the schema
 * @param answer receives `traced_board_answer`; it lives until the next call of this function or one of the two above on the thread
 */
hc_status hc_traced_board(const char *traced, const char **answer);

/**
 * Builds a part in one size and gives its triangles, on the thread of the caller, which may be any, also beside other calls for
 * the same library.
 * @param chord, angle as in hc_fetch_mesh()
 * @param mesh receives the mesh, or null when the call fails. Free it with hc_free_mesh()
 * @return HC_NOT_FOUND when the library has no such part or size; HC_NO_SHAPE, with the reason, when it does not build
 */
hc_status hc_library_mesh(const hc_library *library, const char *part, const char *size, double chord, double angle, const hc_mesh **mesh);

/**
 * Changes gaps of a printer and saves the result as the member's own profile, `printers/<id>.json` in their folder, which is made
 * when it is not there (R-PRT-002 C6 to C8). A gap that changes is marked `edited` with the date; the shipped profiles and those of
 * the space stay as they are. hc_load_printers() then gives the member's copy in their place.
 * @param change `printer_change` in the schema
 * @return HC_BAD_COMMAND, with the reason in hc_last_error(), when the printer is not among them or a gap is out of range;
 * HC_BAD_FILE when the file cannot be written
 */
hc_status hc_save_printer(const hc_printers *printers, const char *member_folder, const char *change);

/**
 * Reads the stock library (R-WOOD-001, A-LIB-1): the built-in lumber and sheet goods, then the files in the folder `stock` of a
 * space's shared folder, then those in `stock` of the member's own folder; what a later one says about a stock counts. The space
 * folder is read on another thread for at most `patienceMs`; while it is away its stocks come from the local copy `cache`. Belongs
 * to no context and can be called on any thread.
 * @param reading `stock_reading` in the schema
 * @return null with the reason in hc_last_error() when `reading` is not one. Free it with hc_free_stock()
 */
hc_stock *hc_load_stock(const char *reading);

/** The stocks as JSON: `stock_library` in the schema. The text lives as long as the stocks. */
const char *hc_stock_text(const hc_stock *stock);

/** Frees stocks; null does nothing. */
void hc_free_stock(hc_stock *stock);

/**
 * Keeps other sizes of a stock, or a new stock, in the library of the member or of the space, or takes what is kept there away, so
 * that the sizes before count again (R-WOOD-001 C5, C6). Each stock is one file, written whole in one step. Belongs to no context;
 * the folder may be slow.
 * @param change `stock_library_change` in the schema
 * @return HC_BAD_COMMAND, with the reason in hc_last_error(), when it is refused: a size that is not above 0, a name that is
 * taken, a space folder that is away, that cannot be written to or whose changes need an approval that this member cannot give
 */
hc_status hc_change_stock_library(const char *change);

/**
 * What the open project has that a sample may include (DLG-LIB-02 E3, S2): `sample_offer` in the schema. The text lasts until the
 * next call on this thread.
 */
hc_status hc_sample_offer(hc_context *context, const char **offer);

/**
 * Publishes the open project as a sample (R-LIB-011 C1 to C3): `sample_publishing` in the schema says where, as whom and what goes
 * along. `state` is `shown`, or `waiting` when the space asks for approval; it lasts until the next call on this thread.
 * @return HC_BAD_COMMAND, with the reason in hc_last_error(), for a title another member's sample has, an empty project or a folder
 * that can't be written
 */
hc_status hc_publish_sample(hc_context *context, const char *publishing, const char **state);

/**
 * Reads the samples the start screen offers (R-LIB-011 C4, C6): `sample_reading` in, `samples` in the schema out. The space folder is
 * read on another thread for at most `patienceMs`; then it is `offline`. Belongs to no context; the text lasts until the next call
 * on this thread.
 */
hc_status hc_read_samples(const char *reading, const char **samples);

/**
 * Approves a sample that waits in the space, or returns it with a reason (R-LIB-011 C3): `sample_change` in the schema.
 * @return HC_BAD_COMMAND for a member who is not the admin, a return without a reason, or a sample that does not wait
 */
hc_status hc_change_samples(const char *change);

#ifdef __cplusplus
}
#endif

#endif
