#ifndef COLOR_H
#define COLOR_H

#include <stdbool.h>
#include <stddef.h>

enum color_mode {
    COLOR_MODE_NONE = 0,
    COLOR_MODE_8    = 8,
    COLOR_MODE_16   = 16,
    COLOR_MODE_256  = 256
};

struct tile_color {
    short fg;
    short bg;
};

/* Detect terminal color capability from TERM and COLORTERM */
enum color_mode color_detect_terminal(void);

/* Return true unless TERM explicitly indicates a dumb terminal */
bool color_terminal_supports_ansi(void);

/* Select color mode from terminal color and pair limits (e.g. ncurses) */
enum color_mode color_select_mode(int max_colors, int max_pairs);

/* Number of distinct tile colors available in the given mode */
int color_palette_size(enum color_mode mode);

/* Foreground and background color indices for a 1-based tile index */
struct tile_color color_for_tile(enum color_mode mode, int tile_index);

/* Format an ANSI SGR escape sequence for the given tile into buf.
 * Returns the number of characters written, or 0 if no color is applied. */
int color_format_ansi(enum color_mode mode, int tile_index, char *buf, size_t buf_size);

#endif
