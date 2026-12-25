// Host driver for the unit tests: one command per line on stdin, fields separated by tabs, one
// answer line per command. SPDX-License-Identifier: AGPL-3.0-or-later
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "course/course.h"
#include "screens/gates/gates.h"
#include "print/sheet.h"
#include "print/tag.h"
#include "see/markers/find.h"
#include "tg_whoopgates_contract.h"

/* the markers in a picture, a byte a pixel: "number:left,top,right,bottom,x,y" each, in pixels; x, y: the corner that is
 * the bottom left one of an upright marker */
static void find_tags(int w, int h, const char *path) {
    uint8_t *px = malloc((size_t)w * (size_t)h);
    FILE *in = fopen(path, "r");
    wg_finder *finder = wg_finder_open(1);
    wg_mark m[TG_CALIBRATION_COLUMNS * TG_CALIBRATION_ROWS + 1];
    if (!px || !in || !finder || fread(px, (size_t)w, (size_t)h, in) != (size_t)h) { puts("no picture"); return; }
    const int n = wg_find(finder, px, w, h, w, m, (int)(sizeof m / sizeof *m));
    for (int i = 0; i < n; i++) {
        const double (*p)[2] = m[i].corner;
        double lo[2] = { p[0][0], p[0][1] }, hi[2] = { p[0][0], p[0][1] };
        for (int k = 1; k < 4; k++)
            for (int a = 0; a < 2; a++) {
                if (p[k][a] < lo[a]) lo[a] = p[k][a];
                if (p[k][a] > hi[a]) hi[a] = p[k][a];
            }
        printf("%s%d:%.2f,%.2f,%.2f,%.2f,%.2f,%.2f", i ? " " : "", m[i].number, lo[0], lo[1], hi[0], hi[1], p[0][0], p[0][1]);
    }
    puts("");
    wg_finder_close(finder);
    fclose(in);
    free(px);
}

static int split(char *line, char **f, int max) {
    int n = 0;
    while (n < max) {
        char *t = strsep(&line, "\t");
        if (!t) break;
        f[n++] = t;
    }
    return n;
}

/* gates as a command carries them: each one's four places, "0 1 3 0;1 1 0 1;" */
static const wg_course *course(const char *s) {
    static wg_course c;
    for (c.n = 0; *s; s = strchr(s, ';') + 1) {
        int *pick = c.gate[c.n++].pick;
        sscanf(s, "%d %d %d %d", &pick[0], &pick[1], &pick[2], &pick[3]);
    }
    return &c;
}

int main(void) {
    static char line[32768];
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\n")] = 0;
        char *f[8];
        int n = split(line, f, 8);
        if (n == 2 && !strcmp(f[0], "markers")) {       /* gates: each one's marker */
            const wg_course *c = course(f[1]);
            for (int i = 0; i < c->n; i++) printf("%s%d", i ? " " : "", wg_course_marker(c, i));
            puts("");
        } else if (n == 2 && !strcmp(f[0], "gate")) {   /* a marker: its gate's places */
            wg_gate g;
            if (wg_gate_of(atoi(f[1]), &g) < 0) puts("none");
            else printf("%d %d %d %d\n", g.pick[0], g.pick[1], g.pick[2], g.pick[3]);
        } else if (n == 2 && !strcmp(f[0], "screen")) {
            /* f[1]: keys by their first letter, "o" for OK. The title and note, the rows ("*" at the selected one, a second line in brackets) and what the last key did. */
            static wg_gates g;
            static const char *const did[] = { "nothing", "changed", "generate", "back", "close" };
            int last = WG_NOTHING;
            wg_gates_begin(&g);
            for (const char *k = f[1]; *k; k++)
                last = wg_gates_key(&g, *k == 'u' ? TG_UI_UP : *k == 'd' ? TG_UI_DOWN : *k == 'l' ? TG_UI_LEFT :
                                        *k == 'r' ? TG_UI_RIGHT : *k == 'o' ? TG_UI_OK : *k == 'b' ? TG_UI_BACK : TG_UI_EXIT);
            printf("%s%s%s%s", g.title, *g.note ? " (" : "", g.note, *g.note ? ")" : "");
            for (int i = 0; i < g.n; i++)
                printf("|%s%s%s%s%s%s%s", i == g.sel ? "*" : "", g.rows[i].label, g.rows[i].value ? ": " : "", g.rows[i].value ? g.rows[i].value : "",
                       g.rows[i].detail ? " (" : "", g.rows[i].detail ? g.rows[i].detail : "", g.rows[i].detail ? ")" : "");
            printf("|%s\n", did[last]);
        } else if (n == 4 && !strcmp(f[0], "sheets")) {
            /* f[1]: gates; f[2]: a paper's place; f[3]: the file to write */
            size_t size;
            char *pdf = wg_sheets(course(f[1]), atoi(f[2]), &size);
            FILE *out = pdf ? fopen(f[3], "w") : NULL;
            puts(out && fwrite(pdf, 1, size, out) == size && fclose(out) == 0 ? "written" : "failed");
            free(pdf);
        } else if (n == 2 && !strcmp(f[0], "tag")) {     /* a marker: its rows, # for black */
            for (int i = 0; i < WG_TAG_CELLS * WG_TAG_CELLS; i++)
                printf("%s%c", i && i % WG_TAG_CELLS == 0 ? " " : "", wg_tag_black(atoi(f[1]), i / WG_TAG_CELLS, i % WG_TAG_CELLS) ? '#' : '.');
            puts("");
        } else if (n == 4 && !strcmp(f[0], "find")) {
            find_tags(atoi(f[1]), atoi(f[2]), f[3]);
        } else puts("?");
    }
    return 0;
}
