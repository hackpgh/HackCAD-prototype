/**
 * @file
 * The part of the C interface for depth pictures: how high a carving is on a grid of samples (R-CAM-031, R-CAM-032). A shell does not
 * include this header: hc_api.h, the only header it includes (A-API-1), includes it. What hc_api.h says about all functions holds here
 * too. The heights that a probe measures on a circuit board are something else: the view `height_map`.
 */
#ifndef HACKCAD_HC_DEPTHS_H
#define HACKCAD_HC_DEPTHS_H

#include "hc_library.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** A depth picture, from a picture file or from a project. Nothing in it changes. */
typedef struct hc_depths hc_depths;

/**
 * Reads a PNG or TIFF file, whatever it is called, with all of its 16 bits; on the calling thread, without a context, changing
 * nothing. It is refused when it has more than 100 million pixels, before any of them is unpacked, and when it is damaged.
 * @param path in UTF-8
 * @param progress may be null
 * @param depths receives what was read, or null when the call fails: HC_BAD_FILE with the reason, or HC_STOPPED when `progress` said so.
 * Free it with hc_free_depths()
 */
hc_status hc_read_depths(const char *path, hc_import_progress progress, void *user, hc_depths **depths);

/**
 * Makes one from the pixels of a picture that the shell has read, such as a JPEG file: 8 bits each for red, green and blue.
 * @param rgb null only asks whether a picture of this size is taken, before it is unpacked; `depths` then receives null
 * @param stride from row to row, in bytes
 * @param depths as for hc_read_depths()
 */
hc_status hc_take_pixels(const unsigned char *rgb, size_t width, size_t height, size_t stride, hc_depths **depths);

/** Makes one from the text that hc_get_depths() or the view `depths_of_model` gave, or that a relief has. Free it with hc_free_depths(). */
hc_status hc_open_depths(const char *kept, hc_depths **depths);

/**
 * Gives what it has. Both texts belong to it.
 * @param kept receives its samples for `depths` of the command `add_carved_relief`
 * @param report receives JSON as `depth_report` in hc_schema.json
 */
hc_status hc_get_depths(const hc_depths *depths, const char **kept, const char **report);

/**
 * Gives its samples for a small picture of it: 8 bits of grey each, white high, by rows from the top one on.
 * @param pixels receives `columns` x `rows` bytes, which belong to it until the next call
 */
hc_status hc_grey_of_depths(hc_depths *depths, const unsigned char **pixels, size_t *columns, size_t *rows);

/**
 * Gives it as a PNG file with 16 bits for each sample (R-CAM-032 C7).
 * @param bytes receives the file, which belongs to it until the next call
 */
hc_status hc_write_depths(hc_depths *depths, const unsigned char **bytes, size_t *size);

/** Frees it; null does nothing. */
void hc_free_depths(hc_depths *depths);

#ifdef __cplusplus
}
#endif

#endif
