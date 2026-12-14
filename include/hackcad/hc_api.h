/**
 * @file
 * The C interface of the HackCAD core: the only header a shell may include (A-API-1).
 *
 * Every function starts with `hc_`, has C linkage and uses C types only. Lengths are in millimetres and angles in
 * degrees. Call all functions for one context from one thread.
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
    HC_BAD_ARGUMENT = 1, /**< A null pointer, or a tolerance out of range. */
    HC_BAD_COMMAND = 2,  /**< The command is not JSON, or a field of it cannot be used; nothing changed. */
    HC_NOT_FOUND = 3,    /**< There is no body with that ID. */
    HC_NO_SHAPE = 4,     /**< The geometry could not be computed. */
    HC_INTERNAL = 5      /**< A fault in HackCAD, or out of memory. */
} hc_status;

/** A document and everything that belongs to it. */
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

/** A context with an empty document, or null when there is no memory. Free it with hc_destroy(). */
hc_context *hc_create(void);

/** Frees a context; null does nothing. Meshes already fetched stay valid. */
void hc_destroy(hc_context *context);

/**
 * Runs one command, UTF-8 JSON such as
 * `{"schema":1,"id":"c1","type":"add_extrude","args":{"width":80,"depth":40,"distance":10}}`.
 *
 * `add_extrude` adds a block with a corner in the origin. Its body is named after its number: `extrude-1`, `extrude-2`.
 * The geometry is not computed here but when its mesh is fetched.
 * @param revision receives the new revision of the document; may be null
 */
hc_status hc_execute(hc_context *context, const char *command, uint64_t *revision);

/**
 * Makes the mesh of a body.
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
