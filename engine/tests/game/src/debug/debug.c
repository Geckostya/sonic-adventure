/* src/debug/debug.c: the debug flag, axes, lines and stage names */
#include "check.h"

#include "debug/debug.c"

#include "fakes/xmtrx.h"
#include "system/pad.h"

#include "src/debug/console.h"

static NJS_MATRIX stack[4];
static NJS_POINT3 at, ends[2];
static const NJS_POINT3COL *drawn;
static int lines;
static Uint32 color;

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    CHECK_INT(attr, NJD_DRAW_NORMAL);
    drawn = p;
    lines = n;
    njCalcPoint(NULL, &zero, &at);
    if (p != &debug_axes) {
        CHECK_INT(p->num, 2);
        CHECK_PTR(p->tex, NULL);
        njCalcPoint(NULL, &p->p[0], &ends[0]);
        njCalcPoint(NULL, &p->p[1], &ends[1]);
        color = p->col->color;
    }
}

#define CHECK_VEC(v, vx, vy, vz)                                               \
    do {                                                                       \
        CHECK_NEAR((v).x, vx, 1e-4F);                                          \
        CHECK_NEAR((v).y, vy, 1e-4F);                                          \
        CHECK_NEAR((v).z, vz, 1e-4F);                                          \
    } while (0)

TEST(the_flag_says_when_it_changes)
{
    CHECK(!debug_set_flag(0));
    CHECK(debug_set_flag(1));
    CHECK(!debug_set_flag(5));
    CHECK(debug_set_flag(0));
    CHECK(!debug_set_flag(0));
}

TEST(axes_stand_at_the_work)
{
    struct task_work work = {0};

    njInitMatrix(stack, 4, 0);
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    debug_draw_axes(&work);
    CHECK_PTR(drawn, &debug_axes);
    CHECK_INT(lines, 3);
    CHECK_VEC(at, 1.0F, 2.0F, 3.0F);
    debug_draw_axes(&work);
    CHECK_VEC(at, 1.0F, 2.0F, 3.0F);
}

TEST(a_line_runs_along_its_way)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR way = {1.0F, 0.0F, -0.5F};

    njInitMatrix(stack, 4, 0);
    debug_draw_line(&pos, &way, 10.0F);
    CHECK_INT(lines, 1);
    CHECK_VEC(ends[0], 1.0F, 2.0F, 3.0F);
    CHECK_VEC(ends[1], 11.0F, 2.0F, -2.0F);
    CHECK_INT(color, 0xffff8000);
}

TEST(what_does_nothing)
{
    fun_8c035f18();
    light_entries[0].func();
    CHECK_INT(light_menu.count, 6);
    CHECK_PTR(light_menu.items[5].value, &dir_light.attr.ispc);
}

#ifdef SA_US
TEST(no_stage_name_prints)
{
    debug_print_stage_name(0, 0);
    CHECK_INT(prints, 0);
}
#else
TEST(frames_are_named_in_hex)
{
    debug_name_frame();
    CHECK_STR(frame_file_name, "frame0000.bmp");
    debug_name_frame();
    CHECK_STR(frame_file_name, "frame0001.bmp");
    frame_file_count = 0x9abf;
    debug_name_frame();
    CHECK_STR(frame_file_name, "frame9ABF.bmp");
    frame_file_count = 0xffff;
    debug_name_frame();
    debug_name_frame();
    CHECK_STR(frame_file_name, "frame0000.bmp");
}

static const char *name(int stage, int act)
{
    console_clear();
    debug_print_stage_name(NJM_LOCATION(2, 3), (Sint16)(stage << 8 | act));
    return console_find(2, 3)->text;
}

TEST(a_stage_prints_by_name)
{
    CHECK_STR(name(STAGE_BEACH, 1), "BEACH 2");
    CHECK_STR(name(STAGE_ALIFE_RACE, 0), "ALIFE RACE");
    CHECK_STR(name(STAGE_ALIFE_RACE, 7), "NO");
    CHECK_STR(name(STAGE_BEACH, 8), "ERROR");
    CHECK_STR(name(STAGE_COUNT, 0), "ERROR");
    CHECK_STR(name(0xff, 0), "ERROR");
}
#endif
