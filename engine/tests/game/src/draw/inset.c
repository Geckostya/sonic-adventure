/* src/draw/inset.c: the box that shows the stage from above player 1 */
#include <stdio.h>
#include <string.h>

#include "check.h"

#include "draw/inset.c"

static char calls[512];

#define CALL(...)                                                              \
    snprintf(calls + strlen(calls), sizeof calls - strlen(calls), __VA_ARGS__)

#define CHECK_CALLS(expected)                                                  \
    do {                                                                       \
        CHECK_STR(calls, expected);                                            \
        calls[0] = 0;                                                          \
    } while (0)

void njUserClipping(Int mode, NJS_POINT2 *p)
{
    if (p == NULL) {
        CALL("clip %d;", (int)mode);
    } else {
        CALL("clip %d %g %g %g %g;", (int)mode, p[0].x, p[0].y, p[1].x, p[1].y);
    }
}

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    int i;

    CHECK_INT(n, 4);
    CHECK_INT(p->num, 4);
    CHECK_FLOAT(pri, 0.1F);
    CHECK_INT(attr, NJD_DRAW_NORMAL);
    CALL("fill");
    for (i = 0; i < 4; i++) {
        CHECK_INT(p->col[i].color, 0xffffffff);
        CALL(" %g,%g", p->p[i].x, p->p[i].y);
    }
    CALL(";");
}

void njSetPerspective(Angle ang)
{
    CALL("perspective %d;", (int)ang);
    _nj_screen_.dist = 7.0F;
}

Bool njPushMatrix(NJS_MATRIX *m)
{
    CALL("push;");
    return TRUE;
}

Bool njPopMatrix(Uint32 n)
{
    CALL("pop %d;", (int)n);
    return TRUE;
}

void njInitView(NJS_VIEW *v)
{
    CHECK_PTR(v, &inset_view);
    CALL("init;");
}

void njRotateViewXRelative(NJS_VIEW *v, Angle ang)
{
    CALL("x %d;", (int)ang);
}

void njRotateViewYRelative(NJS_VIEW *v, Angle ang)
{
    CALL("y %d;", (int)ang);
}

void njRotateViewZRelative(NJS_VIEW *v, Angle ang)
{
    CALL("z %d;", (int)ang);
}

void njTranslateViewRelative(NJS_VIEW *v, Float x, Float y, Float z)
{
    CALL("move %g %g %g;", x, y, z);
}

void njSetView(NJS_VIEW *v)
{
    CHECK_PTR(v, &inset_view);
    CALL("view;");
}

void task_draw_level(int level)
{
    CALL("%d;", level);
}

static struct task made;
static int steps;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 0);
    made.step = step;
    return &made;
}

static void a_step(struct task *task)
{
    CHECK_PTR(task, &made);
    steps++;
}

static void check_screen(Float w, Float h, Float cx, Float cy)
{
    CHECK_FLOAT(_nj_screen_.w, w);
    CHECK_FLOAT(_nj_screen_.h, h);
    CHECK_FLOAT(_nj_screen_.cx, cx);
    CHECK_FLOAT(_nj_screen_.cy, cy);
}

static void up(void)
{
    inset_show();
    CHECK(inset_update());
}

TEST(asks_take_hold_at_the_update)
{
    CHECK(!inset_update());
    inset_show();
    inset_clip(INSET_CLIP_INSIDE);
    CHECK_CALLS("clip 0;");
    CHECK(inset_update());
    inset_hide();
    inset_clip(INSET_CLIP_AROUND);
    CHECK_CALLS("clip 3 12 9 17 13;");
    CHECK(!inset_update());
    inset_toggle();
    CHECK(inset_update());
    CHECK(inset_update());
    inset_toggle();
    CHECK(!inset_update());
}

TEST(inside_takes_the_insets_screen_and_whitens_it)
{
    up();
    inset_clip(INSET_CLIP_INSIDE);
    CHECK_CALLS("clip 2 12 9 17 13;fill 384,288 384,447 575,447 575,288;");
    check_screen(160.0F, 120.0F, 480.0F, 360.0F);
    inset_clip(INSET_CLIP_AROUND);
    check_screen(640.0F, 480.0F, 320.0F, 240.0F);
    inset_clip(INSET_CLIP_INSIDE);
    calls[0] = 0;
    inset_clip(INSET_CLIP_NONE);
    CHECK_CALLS("clip 0;");
    check_screen(640.0F, 480.0F, 320.0F, 240.0F);
}

TEST(sizes_change_by_their_clipping)
{
    up();
    inset_set_size(INSET_CLIP_INSIDE, 64.0F, 32.0F);
    inset_set_size(INSET_CLIP_AROUND, 600.0F, 400.0F);
    inset_clip(INSET_CLIP_INSIDE);
    check_screen(64.0F, 32.0F, 480.0F, 360.0F);
    inset_clip(INSET_CLIP_NONE);
    check_screen(600.0F, 400.0F, 320.0F, 240.0F);
    inset_resize(INSET_CLIP_INSIDE, 96.0F, 48.0F);
    inset_resize(INSET_CLIP_NONE, 640.0F, 480.0F);
    inset_clip(INSET_CLIP_INSIDE);
    check_screen(96.0F, 48.0F, 480.0F, 360.0F);
    inset_clip(INSET_CLIP_AROUND);
    check_screen(640.0F, 480.0F, 320.0F, 240.0F);
    inset_set_size(INSET_CLIP_NONE, 320.0F, 200.0F);
    inset_clip(INSET_CLIP_AROUND);
    check_screen(320.0F, 200.0F, 320.0F, 240.0F);
}

TEST(tiles_are_held_within_the_screen)
{
    up();
    inset_set_size(INSET_CLIP_INSIDE, 2000.0F, 2000.0F);
    inset_clip(INSET_CLIP_AROUND);
    CHECK_CALLS("clip 3 0 0 20 15;");
}

TEST(the_kept_task_steps_once_more)
{
    inset_step_task();
    inset_create_task(a_step);
    inset_step_task();
    CHECK_INT(steps, 1);
    made.step = NULL;
    inset_step_task();
    CHECK_INT(steps, 1);
}

TEST(it_draws_the_levels_from_above_player_1)
{
    static struct task_work work;

    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    player_work[1] = &work;
    _nj_screen_.dist = 500.0F;
    inset_draw();
    CHECK_CALLS("");
    up();
    inset_draw();
    CHECK_CALLS("perspective 5461;push;init;z 0;x -16384;y 0;move 1 102 3;"
                "view;1;2;3;4;5;6;7;pop 1;");
    CHECK_FLOAT(_nj_screen_.dist, 500.0F);
}
