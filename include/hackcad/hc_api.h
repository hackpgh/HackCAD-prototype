/**
 * @file
 * The C interface of the HackCAD core: the only header a shell may include (A-API-1).
 *
 * Every function starts with `hc_`, has C linkage and uses C types only. Texts are UTF-8 and end with a zero. Lengths
 * are in millimetres and angles in degrees. Call all functions for one context from one thread.
 *
 * Commands and events are JSON. The file `hc_schema.json` beside this one describes them all.
 */
#ifndef HACKCAD_HC_API_H
#define HACKCAD_HC_API_H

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
    HC_BAD_FILE = 8       /**< The file cannot be read or written, or is not a document. */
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

/** The app's name in UTF-8. The text lives as long as the program; do not free it. */
const char *hc_app_name(void);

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
 * Opens a file that hc_save() wrote, in the place of the document that is open, if any. When it fails, that one stays.
 * There is nothing to undo afterwards.
 */
hc_status hc_open(hc_context *context, const char *path);

/** Writes the document to a file, over an older one. What can be undone stays the same. */
hc_status hc_save(hc_context *context, const char *path);

/** Closes the document. Until hc_new() or hc_open(), calls that need one return HC_NO_DOCUMENT. */
hc_status hc_close(hc_context *context);

/**
 * Runs one command, such as `{"schema":1,"id":"c1","type":"create_part","args":{"name":"Box"}}`.
 *
 * The `id` is the sender's choice and may be used once. A refused command changes nothing, and hc_last_error() names
 * the field. The geometry is not computed here but when a mesh is fetched.
 * @param revision receives the new revision of the document; may be null
 */
hc_status hc_execute(hc_context *context, const char *command, uint64_t *revision);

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
 * Makes the mesh of a body as it is now. Every extrude is a body with the ID of its feature, such as `extrude-1`.
 * @param chord the furthest the mesh may be from the true surface, at least 0.0001
 * @param angle the largest angle between neighbouring facets of a round face, from 1 to 90
 * @param mesh receives the mesh, or null when the call fails. Free it with hc_free_mesh()
 */
hc_status hc_fetch_mesh(hc_context *context, const char *body, double chord, double angle, const hc_mesh **mesh);

/** Frees a mesh; null does nothing. */
void hc_free_mesh(const hc_mesh *mesh);

#ifdef __cplusplus
}
#endif

#endif
