#include <stdlib.h>
#include <ncurses.h>
#include <unistd.h>
#include "color.h"
#include "gfx.h"
#include "merge.h"
#include <libintl.h>
#include <locale.h>

#define iterate(n, expression)\
    do {\
        int i;\
        for (i = 0; i < n; ++i) { expression; }\
    } while (0)

struct gfx_state {
    WINDOW *window;
    size_t window_height, window_width;
    enum color_mode color_mode;
    int palette_size;
};

struct gfx_state* gfx_init(struct gamestate *g)
{
    initscr();
    cbreak();
    keypad(stdscr, true);
    noecho();
    curs_set(FALSE);
    refresh();

    struct gfx_state *s = malloc(sizeof(struct gfx_state));
    if (!s) return NULL;

    s->window_height = g->opts->grid_height * (g->print_width + 2) + 3;
    s->window_width  = g->opts->grid_width * (g->print_width + 2) + 1;
    s->window = newwin(s->window_height, s->window_width, 1, 1);
    keypad(s->window, TRUE);

    s->color_mode = COLOR_MODE_NONE;
    s->palette_size = 0;

    if (g->opts->enable_color && has_colors()) {
        start_color();

        short default_bg = COLOR_BLACK;
#ifdef NCURSES_VERSION
        if (use_default_colors() == OK)
            default_bg = -1;
#endif

        s->color_mode = color_select_mode(COLORS, COLOR_PAIRS);
        s->palette_size = color_palette_size(s->color_mode);

        for (int i = 0; i < s->palette_size; ++i) {
            struct tile_color c = color_for_tile(s->color_mode, i + 1);
            short bg = (c.bg < 0) ? default_bg : c.bg;
            init_pair((short)(i + 1), c.fg, bg);
        }
    }

    return s;
}

void gfx_draw(struct gfx_state *s, struct gamestate *g)
{
    if (g->score_last)
        mvwprintw(s->window, 0, 0, gettext("Score: %d (+%d)\n"), g->score, g->score_last);
    else
        mvwprintw(s->window, 0, 0, gettext("Score: %d\n"), g->score);

    if (g->score >= g->score_high)
        g->score_high = g->score;

    mvwprintw(s->window, 1, 0, gettext("   Hil: %d\n"), g->score_high);

    wattron(s->window, A_DIM);
    iterate(g->opts->grid_width * (g->print_width + 2) + 1, waddch(s->window, '-'));
    wattroff(s->window, A_DIM);

    int x, y,
        xpos = 0,
        ypos = 3;

    for (y = 0; y < g->opts->grid_height; ++y, ++ypos, xpos = 0) {
        wattron(s->window, A_DIM);
        mvwprintw(s->window, ypos, xpos++, "|");
        wattroff(s->window, A_DIM);

        for (x = 0; x < g->opts->grid_width; ++x) {
            if (g->grid[x][y]) {
                int pair = s->palette_size > 0
                    ? ((g->grid[x][y] - 1) % s->palette_size) + 1
                    : 0;
                if (pair)
                    wattron(s->window, COLOR_PAIR(pair));
                mvwprintw(s->window, ypos, xpos, "%-*ld", g->print_width, merge_value(g->grid[x][y]));
                mvwprintw(s->window, ypos, xpos + g->print_width, " ");
                if (pair)
                    wattroff(s->window, COLOR_PAIR(pair));

                wattron(s->window, A_DIM);
                mvwprintw(s->window, ypos, xpos + g->print_width + 1, "|");
                wattroff(s->window, A_DIM);
            }
            else {
                wattron(s->window, A_DIM);
                iterate(g->print_width + 1, waddch(s->window, ' '));
                waddch(s->window, '|');
                wattroff(s->window, A_DIM);
            }

            xpos += (g->print_width + 2);
        }
    }

    wattron(s->window, A_DIM);
    iterate(g->opts->grid_height * (g->print_width + 2) + 1, waddch(s->window, '-'));
    wattroff(s->window, A_DIM);
    wrefresh(s->window);
}

int gfx_getch(struct gfx_state *s)
{
    int c = wgetch(s->window);

    /* Flush buffer */
    nodelay(s->window, TRUE);
    while (wgetch(s->window) != ERR);
    nodelay(s->window, FALSE);

    switch (c)
    {
	case KEY_UP:
		return INPUT_UP;
		break;
	case KEY_DOWN:
		return INPUT_DOWN;
		break;
	case KEY_RIGHT:
		return INPUT_RIGHT;
		break;
	case KEY_LEFT:
		return INPUT_LEFT;
		break;

	default:
		return c;
		break;
	
    }
}

void gfx_sleep(int ms)
{
    usleep(ms * 1000);
}

void gfx_destroy(struct gfx_state *s)
{
    free(s);
    endwin();
}
