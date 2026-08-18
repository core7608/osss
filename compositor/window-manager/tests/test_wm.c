/* Aura OS — aura-shell: window manager unit tests. GPL-3.0-or-later. */
#include "wm.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(cond) do { \
    if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
                   failures++; } \
} while (0)

static void test_focus_and_zorder(void)
{
    AuraWm *wm = wm_create(3);
    AuraWindow *a = wm_add(wm), *b = wm_add(wm), *c = wm_add(wm);
    a->mapped = b->mapped = c->mapped = true;
    a->width = b->width = c->width = 400;
    a->height = b->height = c->height = 300;
    a->x = a->y = 0; b->x = 50; b->y = 50; c->x = 100; c->y = 100;

    wm_focus(wm, a);
    wm_focus(wm, b);
    wm_focus(wm, c);
    CHECK(wm_focused(wm) == c);

    /* point inside all three -> topmost (c) wins */
    CHECK(wm_window_at(wm, 150, 150) == c);
    /* point only inside a -> a */
    CHECK(wm_window_at(wm, 20, 20) == a);

    wm_focus(wm, a); /* restack: a on top */
    CHECK(wm_window_at(wm, 150, 150) == a);
    wm_destroy(wm);
}

static void test_zoom_roundtrip(void)
{
    AuraWm *wm = wm_create(1);
    AuraWindow *w = wm_add(wm);
    w->mapped = true; w->x = 100; w->y = 200; w->width = 640; w->height = 480;

    wm_zoom_toggle(wm, w, 1920, 1080, 28);
    CHECK(w->zoomed && w->x == 8 && w->y == 36);
    CHECK(w->width == 1920 - 16 && w->height == 1080 - 28 - 16);
    wm_zoom_toggle(wm, w, 1920, 1080, 28);
    CHECK(!w->zoomed && w->x == 100 && w->y == 200 &&
          w->width == 640 && w->height == 480);
    wm_destroy(wm);
}

static void test_minimize_restore(void)
{
    AuraWm *wm = wm_create(1);
    AuraWindow *w = wm_add(wm);
    w->mapped = true;
    wm_minimize(wm, w);
    CHECK(w->minimized && !wm_visible(wm, w));
    CHECK(wm->min_n == 1);
    wm_restore(wm, w);
    CHECK(!w->minimized && wm_visible(wm, w));
    CHECK(wm_focused(wm) == w);
    wm_destroy(wm);
}

static void test_spaces(void)
{
    AuraWm *wm = wm_create(3);
    AuraWindow *w = wm_add(wm);
    w->mapped = true;
    w->space = 1;
    CHECK(!wm_visible(wm, w));      /* active space 0 */
    wm_space_switch(wm, 1);
    CHECK(wm_visible(wm, w));
    wm_space_switch(wm, -1);
    CHECK(!wm_visible(wm, w));
    wm_space_switch(wm, 1);
    wm_space_move_window(wm, w, -1);
    CHECK(w->space == 0 && !wm_visible(wm, w)); /* active space still 1 */
    wm_space_switch(wm, -1);
    CHECK(wm_visible(wm, w));
    wm_destroy(wm);
}

static void test_overview_layout(void)
{
    AuraWm *wm = wm_create(1);
    int rects[16][4];
    size_t i, n;
    int w, h;

    for (i = 0; i < 8; i++) {
        AuraWindow *win = wm_add(wm);
        win->mapped = true;
    }
    n = wm_overview_layout(wm, 1920, 1080, rects, 16);
    CHECK(n == 8);
    for (i = 0; i < n; i++) {
        w = rects[i][2]; h = rects[i][3];
        CHECK(rects[i][0] >= 0 && rects[i][1] >= 0);
        CHECK(rects[i][0] + w <= 1920 && rects[i][1] + h <= 1080);
        CHECK(w > 200 && h > 100);
    }
    /* distinct positions (no two cells share their top-left) */
    for (i = 0; i < n; i++) {
        size_t j;
        for (j = i + 1; j < n; j++)
            CHECK(rects[i][0] != rects[j][0] || rects[i][1] != rects[j][1]);
    }
    wm_destroy(wm);
}

static void test_traffic_lights(void)
{
    AuraWm *wm = wm_create(1);
    AuraWindow *w = wm_add(wm);
    /* diameter 12, gap 8, margin 12, titlebar 32: centers at 18, 38, 58 */
    CHECK(wm_traffic_light_at(w, 18, 16, 32, 12, 8, 12) == AURA_TL_CLOSE);
    CHECK(wm_traffic_light_at(w, 38, 16, 32, 12, 8, 12) == AURA_TL_MINIMIZE);
    CHECK(wm_traffic_light_at(w, 58, 16, 32, 12, 8, 12) == AURA_TL_ZOOM);
    /* between buttons (x=28 sits in the 24..32 gap): none */
    CHECK(wm_traffic_light_at(w, 28, 16, 32, 12, 8, 12) == AURA_TL_NONE);
    /* outside titlebar: none */
    CHECK(wm_traffic_light_at(w, 18, 40, 32, 12, 8, 12) == AURA_TL_NONE);
    wm_destroy(wm);
}

static void test_stages(void)
{
    AuraWm *wm = wm_create(1);
    AuraWindow *a = wm_add(wm), *b = wm_add(wm), *c = wm_add(wm);
    AuraWindow *out[8];
    a->mapped = b->mapped = c->mapped = true;

    wm_stage_set(wm, a, "Work");
    wm_stage_set(wm, b, "Work");
    wm_stage_set(wm, c, "Play");
    CHECK(wm->nstages == 2);
    CHECK(wm_stage_windows(wm, "Work", out, 8) == 2);
    CHECK(out[0] == a && out[1] == b);
    CHECK(wm_stage_windows(wm, "Play", out, 8) == 1);
    CHECK(out[0] == c);
    wm_destroy(wm);
}

static void test_resize_clamp(void)
{
    AuraWm *wm = wm_create(1);
    AuraWindow *w = wm_add(wm);
    wm_resize(wm, w, 50, 60);
    CHECK(w->width == 160 && w->height == 120);
    wm_resize(wm, w, 800, 600);
    CHECK(w->width == 800 && w->height == 600);
    wm_destroy(wm);
}

int main(void)
{
    printf("aura-wm unit tests\n");
    test_focus_and_zorder();
    test_zoom_roundtrip();
    test_minimize_restore();
    test_spaces();
    test_overview_layout();
    test_traffic_lights();
    test_stages();
    test_resize_clamp();
    if (failures) {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
