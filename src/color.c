#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "color.h"

#define ARRAY_LEN(arr) ((int)(sizeof(arr) / sizeof((arr)[0])))

/* 8-color palette: 7 standard ANSI colors (1..7) */
static const struct tile_color palette_8[] = {
#ifdef INVERT_COLORS
    { 0, 1 }, /* Red */
    { 0, 2 }, /* Green */
    { 0, 3 }, /* Yellow */
    { 0, 4 }, /* Blue */
    { 0, 5 }, /* Magenta */
    { 0, 6 }, /* Cyan */
    { 0, 7 }, /* White */
#else
    { 1, -1 }, /* Red */
    { 2, -1 }, /* Green */
    { 3, -1 }, /* Yellow */
    { 4, -1 }, /* Blue */
    { 5, -1 }, /* Magenta */
    { 6, -1 }, /* Cyan */
    { 7, -1 }, /* White */
#endif
};

/* 16-color palette: 14 standard + bright ANSI/aixterm colors (1..7, 9..15) */
static const struct tile_color palette_16[] = {
#ifdef INVERT_COLORS
    { 0,  7  }, /* 2:    Light Gray */
    { 0,  15 }, /* 4:    Bright White */
    { 0,  3  }, /* 8:    Yellow */
    { 0,  11 }, /* 16:   Bright Yellow */
    { 15, 1  }, /* 32:   Red */
    { 0,  9  }, /* 64:   Bright Red */
    { 0,  2  }, /* 128:  Green */
    { 0,  10 }, /* 256:  Bright Green */
    { 0,  6  }, /* 512:  Cyan */
    { 0,  14 }, /* 1024: Bright Cyan */
    { 15, 5  }, /* 2048: Magenta */
    { 0,  13 }, /* 12:   Bright Magenta */
    { 15, 4  }, /* 13:   Blue */
    { 0,  12 }, /* 14:   Bright Blue */
#else
    { 7,  -1 },
    { 15, -1 },
    { 3,  -1 },
    { 11, -1 },
    { 1,  -1 },
    { 9,  -1 },
    { 2,  -1 },
    { 10, -1 },
    { 6,  -1 },
    { 14, -1 },
    { 5,  -1 },
    { 13, -1 },
    { 4,  -1 },
    { 12, -1 },
#endif
};

/* 256-color palette: 17 distinct xterm-256 colors (standard 2048 + Fibonacci) */
static const struct tile_color palette_256[] = {
#ifdef INVERT_COLORS
    { 232, 253 }, /* 2:    Light Gray */
    { 232, 223 }, /* 4:    Warm Beige */
    { 232, 215 }, /* 8:    Light Orange */
    { 232, 208 }, /* 16:   Orange */
    { 231, 203 }, /* 32:   Coral Red */
    { 231, 160 }, /* 64:   Deep Red */
    { 232, 228 }, /* 128:  Pale Yellow */
    { 232, 220 }, /* 256:  Gold */
    { 232, 114 }, /* 512:  Soft Green */
    { 232, 39  }, /* 1024: Sky Blue */
    { 231, 135 }, /* 2048: Vivid Purple */
    { 231, 201 }, /* 12:   Magenta */
    { 232, 45  }, /* 13:   Bright Cyan */
    { 232, 40  }, /* 14:   Vivid Green */
    { 231, 33  }, /* 15:   Royal Blue */
    { 231, 198 }, /* 16:   Hot Pink */
    { 231, 244 }, /* 17:   Slate Gray */
#else
    { 253, -1 },
    { 223, -1 },
    { 215, -1 },
    { 208, -1 },
    { 203, -1 },
    { 160, -1 },
    { 228, -1 },
    { 220, -1 },
    { 114, -1 },
    { 39,  -1 },
    { 135, -1 },
    { 201, -1 },
    { 45,  -1 },
    { 40,  -1 },
    { 33,  -1 },
    { 198, -1 },
    { 244, -1 },
#endif
};

static bool equals_ci(const char *a, const char *b)
{
    if (!a || !b)
        return false;
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return false;
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

static bool contains_ci(const char *haystack, const char *needle)
{
    if (!haystack || !needle || !*needle)
        return false;
    size_t nlen = strlen(needle);
    for (const char *p = haystack; *p; ++p) {
        size_t i = 0;
        while (i < nlen && p[i] &&
               tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i])) {
            ++i;
        }
        if (i == nlen)
            return true;
    }
    return false;
}

static bool matches_term_prefix(const char *term, const char *prefix)
{
    if (!term || !prefix)
        return false;
    size_t len = strlen(prefix);
    for (size_t i = 0; i < len; ++i) {
        if (!term[i] ||
            tolower((unsigned char)term[i]) != tolower((unsigned char)prefix[i]))
            return false;
    }
    return term[len] == '\0' || term[len] == '-' || term[len] == '+' || term[len] == '.';
}

bool color_terminal_supports_ansi(void)
{
    const char *term = getenv("TERM");
    if (term && equals_ci(term, "dumb"))
        return false;
    return true;
}

enum color_mode color_detect_terminal(void)
{
    const char *term = getenv("TERM");
    const char *colorterm = getenv("COLORTERM");

    if (term && equals_ci(term, "dumb"))
        return COLOR_MODE_NONE;

    if (colorterm && (contains_ci(colorterm, "truecolor") || contains_ci(colorterm, "24bit")))
        return COLOR_MODE_256;

    if (!term || term[0] == '\0')
        return COLOR_MODE_NONE;

    /* 256-color and direct-color terminals */
    if (contains_ci(term, "256color") ||
        contains_ci(term, "-256") ||
        contains_ci(term, "-direct") ||
        contains_ci(term, "kitty") ||
        contains_ci(term, "ghostty") ||
        matches_term_prefix(term, "alacritty") ||
        matches_term_prefix(term, "foot") ||
        matches_term_prefix(term, "wezterm") ||
        matches_term_prefix(term, "iterm") ||
        matches_term_prefix(term, "iterm2") ||
        matches_term_prefix(term, "mintty") ||
        matches_term_prefix(term, "contour") ||
        matches_term_prefix(term, "rio") ||
        matches_term_prefix(term, "ms-terminal")) {
        return COLOR_MODE_256;
    }

    /* 16-color and 88-color terminals (88-color shares standard 0..15 indices) */
    if (contains_ci(term, "16color") ||
        contains_ci(term, "88color") ||
        matches_term_prefix(term, "rxvt-unicode") ||
        matches_term_prefix(term, "fbterm")) {
        return COLOR_MODE_16;
    }

    /* 8-color ANSI / VT100-compatible terminals */
    static const char *const terms_8[] = {
        "xterm", "tmux", "screen", "rxvt", "ansi", "linux",
        "vt100", "vt102", "vt220", "vt320", "vt420", "vt520",
        "putty", "konsole", "gnome", "vte", "eterm", "aterm",
        "st", "cygwin", "cons25", "pcansi", "scoansi", "interix",
        "mlterm", "dvtm", "nxterm", "kterm", "jfbterm", "hurd",
        "wsvt25"
    };

    if (contains_ci(term, "color"))
        return COLOR_MODE_8;

    for (int i = 0; i < ARRAY_LEN(terms_8); ++i) {
        if (matches_term_prefix(term, terms_8[i]))
            return COLOR_MODE_8;
    }

    if (colorterm && colorterm[0] != '\0')
        return COLOR_MODE_8;

    return COLOR_MODE_NONE;
}

enum color_mode color_select_mode(int max_colors, int max_pairs)
{
    if (max_colors >= 256 && max_pairs > ARRAY_LEN(palette_256))
        return COLOR_MODE_256;
    if (max_colors >= 16 && max_pairs > ARRAY_LEN(palette_16))
        return COLOR_MODE_16;
    if (max_colors >= 8 && max_pairs > ARRAY_LEN(palette_8))
        return COLOR_MODE_8;
    return COLOR_MODE_NONE;
}

int color_palette_size(enum color_mode mode)
{
    switch (mode) {
    case COLOR_MODE_256:
        return ARRAY_LEN(palette_256);
    case COLOR_MODE_16:
        return ARRAY_LEN(palette_16);
    case COLOR_MODE_8:
        return ARRAY_LEN(palette_8);
    case COLOR_MODE_NONE:
    default:
        return 0;
    }
}

struct tile_color color_for_tile(enum color_mode mode, int tile_index)
{
    struct tile_color none = { -1, -1 };
    if (tile_index <= 0)
        return none;

    int idx;
    switch (mode) {
    case COLOR_MODE_256:
        idx = (tile_index - 1) % ARRAY_LEN(palette_256);
        return palette_256[idx];
    case COLOR_MODE_16:
        idx = (tile_index - 1) % ARRAY_LEN(palette_16);
        return palette_16[idx];
    case COLOR_MODE_8:
        idx = (tile_index - 1) % ARRAY_LEN(palette_8);
        return palette_8[idx];
    case COLOR_MODE_NONE:
    default:
        return none;
    }
}

static int ansi_sgr_fg_16(short color)
{
    return color < 8 ? 30 + color : 90 + (color - 8);
}

static int ansi_sgr_bg_16(short color)
{
    return color < 8 ? 40 + color : 100 + (color - 8);
}

int color_format_ansi(enum color_mode mode, int tile_index, char *buf, size_t buf_size)
{
    if (!buf || buf_size == 0)
        return 0;

    buf[0] = '\0';

    if (mode == COLOR_MODE_NONE || tile_index <= 0)
        return 0;

    struct tile_color c = color_for_tile(mode, tile_index);
    if (c.fg < 0)
        return 0;

    int n = 0;
    switch (mode) {
    case COLOR_MODE_256:
        if (c.bg >= 0)
            n = snprintf(buf, buf_size, "\033[38;5;%d;48;5;%dm", c.fg, c.bg);
        else
            n = snprintf(buf, buf_size, "\033[38;5;%dm", c.fg);
        break;
    case COLOR_MODE_16:
        if (c.bg >= 0)
            n = snprintf(buf, buf_size, "\033[%d;%dm",
                         ansi_sgr_fg_16(c.fg), ansi_sgr_bg_16(c.bg));
        else
            n = snprintf(buf, buf_size, "\033[%dm", ansi_sgr_fg_16(c.fg));
        break;
    case COLOR_MODE_8:
        if (c.bg >= 0)
            n = snprintf(buf, buf_size, "\033[%d;%dm", 30 + c.fg, 40 + c.bg);
        else
            n = snprintf(buf, buf_size, "\033[%dm", 30 + c.fg);
        break;
    case COLOR_MODE_NONE:
    default:
        return 0;
    }

    return n > 0 ? n : 0;
}
