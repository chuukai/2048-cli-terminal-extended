#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include "color.h"
#include "merge.h"
#include "gfx.h"
#include <libintl.h>
#include <locale.h>

#define iterate(n, expression)\
    do {\
        int i;\
        for (i = 0; i < n; ++i) { expression; }\
    } while (0)

struct gfx_state {
    struct termios oldt, newt;
    enum color_mode color_mode;
    bool clear_screen;
};

struct gfx_state* gfx_init(struct gamestate *g)
{
    struct gfx_state *s = malloc(sizeof(struct gfx_state));
    if (!s) return NULL;
    tcgetattr(STDIN_FILENO, &s->oldt);
    s->newt = s->oldt;
    s->newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &s->newt);

    s->color_mode = g->opts->enable_color ? color_detect_terminal() : COLOR_MODE_NONE;
#ifdef VT100
    s->clear_screen = color_terminal_supports_ansi();
#else
    s->clear_screen = false;
#endif

    return s;
}

void gfx_draw(struct gfx_state *s, struct gamestate *g)
{
    if (s->clear_screen) {
        printf("\033[2J\033[H");
    }

    if (g->score_last)
        printf(gettext("Score: %ld (+%ld)\n"), g->score, g->score_last);
    else
        printf(gettext("Score: %ld\n"), g->score);

    if (g->score >= g->score_high)
        g->score_high = g->score;

    printf(gettext("   Hi: %ld\n"), g->score_high);

    iterate((g->print_width + 2) * g->opts->grid_width + 1, printf("-")); printf("\n");

    int x, y;
    char ansi_buf[32];
    for (y = 0; y < g->opts->grid_height; ++y) {
        printf("|");

        for (x = 0; x < g->opts->grid_width; ++x) {
            if (g->grid[x][y]) {
                if (s->color_mode != COLOR_MODE_NONE &&
                    color_format_ansi(s->color_mode, g->grid[x][y], ansi_buf, sizeof(ansi_buf)) > 0) {
                    printf("%s%*ld \033[0m|", ansi_buf, g->print_width, merge_value(g->grid[x][y]));
                } else {
                    printf("%*ld |", g->print_width, merge_value(g->grid[x][y]));
                }
            } else {
                printf("%*s |", g->print_width, "");
            }
        }
        printf("\n");
    }

    iterate((g->print_width + 2) * g->opts->grid_width + 1, printf("-")); printf("\n\n");
    fflush(stdout);
}

int gfx_getch(struct gfx_state *s)
{
    (void) s;
    return getchar();
}

void gfx_sleep(int ms)
{
    usleep(ms * 1000);
}

void gfx_destroy(struct gfx_state *s)
{
    tcsetattr(STDIN_FILENO, TCSANOW, &s->oldt);
    free(s);
}
