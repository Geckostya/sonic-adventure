/* a collision record's shapes drawn, src/collision/draw.c: the record's
 * guards, each kind's model and matrix moves, the task's place and turn in
 * either order, the turn undone for upright kinds, angles of 0 skipped, the
 * world and unturned flags, and the attack's color with the clear one
 * after. the matrix calls are logged as a trace, one word a call */
#include "check.h"

#include <stdio.h>
#include <string.h>

#include "collision/draw.c"

/* ---- the trace ---------------------------------------------------------------- */

static char trace[4096];

static void add(const char *format, double a, double b, double c)
{
    size_t used = strlen(trace);

    if (used > 0) {
        trace[used++] = ' ';
    }
    snprintf(trace + used, sizeof trace - used, format, a, b, c);
}

Bool njPushMatrix(NJS_MATRIX *m)
{
    CHECK_PTR(m, NULL);
    add("push", 0, 0, 0);
    return TRUE;
}

Bool njPopMatrix(Uint32 n)
{
    CHECK_INT(n, 1);
    add("pop", 0, 0, 0);
    return TRUE;
}

void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    CHECK_PTR(m, NULL);
    add("t(%g,%g,%g)", x, y, z);
}

void njTranslateV(NJS_MATRIX *m, NJS_VECTOR *v)
{
    CHECK_PTR(m, NULL);
    add("v(%g,%g,%g)", v->x, v->y, v->z);
}

void njScale(NJS_MATRIX *m, Float sx, Float sy, Float sz)
{
    CHECK_PTR(m, NULL);
    add("s(%g,%g,%g)", sx, sy, sz);
}

void njRotateX(NJS_MATRIX *m, Angle ang)
{
    CHECK_PTR(m, NULL);
    add("x%g", (double)ang, 0, 0);
}

void njRotateY(NJS_MATRIX *m, Angle ang)
{
    CHECK_PTR(m, NULL);
    add("y%g", (double)ang, 0, 0);
}

void njRotateZ(NJS_MATRIX *m, Angle ang)
{
    CHECK_PTR(m, NULL);
    add("z%g", (double)ang, 0, 0);
}

static NJS_MODEL models[6];

void njSimpleDrawModel(NJS_MODEL *model)
{
    static const char *names[6] = {"sphere", "cylinder", "cube",
                                   "dome",   "tube",     "?"};
    int at = (int)(model - models);

    add(at >= 0 && at < 6 ? names[at] : "null", 0, 0, 0);
    if (at < 0 || at >= 6) {
        CHECK_PTR(model, NULL);
    }
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    if (mat == (NJS_ARGB *)&collision_draw_clear) {
        add("clear", 0, 0, 0);
    } else {
        int at = (int)(mat - (NJS_ARGB *)collision_draw_colors);

        CHECK(at >= 0 && at < ATTACK_COLORS);
        add("c%g", at, 0, 0);
    }
}

/* ---- a record -------------------------------------------------------------- */

static struct collision_work record;
static struct collision_shape shapes[4];
static struct task owner;
static struct task_work work;

static void setup(void)
{
    marker_object.model = &models[0];
    marker_cylinder_object.model = &models[1];
    marker_cube_object->model = &models[2];
    marker_dome_object.model = &models[3];
    marker_tube_object.model = &models[4];
    record.count = 1;
    record.shapes = shapes;
    record.owner = &owner;
    owner.work = &work;
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    trace[0] = '\0';
}

static struct collision_shape *shape(Uint32 flags, Float radius, Float y,
                                     Float z)
{
    struct collision_shape *s = &shapes[0];

    s->flags = flags;
    s->radius = radius;
    s->size_y = y;
    s->size_z = z;
    s->center.x = 4.0F;
    s->center.y = 5.0F;
    s->center.z = 6.0F;
    return s;
}

static void draws(const char *expected)
{
    trace[0] = '\0';
    collision_draw(&record);
    CHECK_STR(trace, expected);
}

/* ---- the guards ------------------------------------------------------------ */

TEST(nothing_without_a_record_shapes_an_owner_or_its_work)
{
    setup();
    shape(SHAPE_SPHERE, 10.0F, 0.0F, 0.0F);
    collision_draw(NULL);
    record.count = 0;
    collision_draw(&record);
    record.count = 1;
    record.shapes = NULL;
    collision_draw(&record);
    record.shapes = shapes;
    record.owner = NULL;
    collision_draw(&record);
    record.owner = &owner;
    owner.work = NULL;
    collision_draw(&record);
    CHECK_STR(trace, "");
    collision_draw_shape(NULL, &work);
    collision_draw_shape(shapes, NULL);
    CHECK_STR(trace, "");
}

TEST(every_shape_draws)
{
    setup();
    record.count = 3;
    shape(SHAPE_SPHERE, 10.0F, 0.0F, 0.0F);
    shapes[1] = shapes[0];
    shapes[2] = shapes[0];
    shapes[1].radius = 20.0F;
    shapes[2].radius = 30.0F;
    draws("push v(1,2,3) v(4,5,6) s(1,1,1) c0 sphere clear pop "
          "push v(1,2,3) v(4,5,6) s(2,2,2) c0 sphere clear pop "
          "push v(1,2,3) v(4,5,6) s(3,3,3) c0 sphere clear pop");
}

TEST(kinds_without_a_draw)
{
    static const Uint32 kinds[] = {SHAPE_BOUND, 8, 0xf};
    int i;

    setup();
    for (i = 0; i < 3; i++) {
        shape(kinds[i], 10.0F, 10.0F, 10.0F);
        draws("");
    }
}

/* ---- the place ------------------------------------------------------------- */

TEST(the_place_turns_with_the_task_zxy)
{
    setup();
    shape(SHAPE_SPHERE, 10.0F, 0.0F, 0.0F);
    work.ang.x = 0x100;
    work.ang.y = 0x200;
    work.ang.z = 0x300;
    draws("push v(1,2,3) z768 x256 y512 v(4,5,6) s(1,1,1) c0 sphere clear "
          "pop");
}

TEST(the_place_turns_with_the_task_yzx)
{
    setup();
    shape(SHAPE_SPHERE | SHAPE_TURN_YZX, 10.0F, 0.0F, 0.0F);
    work.ang.x = 0x100;
    work.ang.y = 0x200;
    work.ang.z = 0x300;
    draws("push v(1,2,3) y512 z768 x256 v(4,5,6) s(1,1,1) c0 sphere clear "
          "pop");
}

TEST(the_place_skips_angles_of_0)
{
    setup();
    shape(SHAPE_SPHERE, 10.0F, 0.0F, 0.0F);
    work.ang.y = 0x200;
    draws("push v(1,2,3) y512 v(4,5,6) s(1,1,1) c0 sphere clear pop");
    shapes[0].flags = SHAPE_SPHERE | SHAPE_TURN_YZX;
    work.ang.y = 0;
    work.ang.x = 5;
    draws("push v(1,2,3) x5 v(4,5,6) s(1,1,1) c0 sphere clear pop");
}

TEST(an_unturned_shape_moves_with_its_task_only)
{
    setup();
    shape(SHAPE_SPHERE | SHAPE_UNTURNED, 10.0F, 0.0F, 0.0F);
    work.ang.y = 0x200;
    draws("push v(1,2,3) v(4,5,6) s(1,1,1) c0 sphere clear pop");
}

TEST(a_shape_in_the_world_ignores_its_task)
{
    setup();
    shape(SHAPE_SPHERE | SHAPE_IN_WORLD | SHAPE_TURN_YZX, 10.0F, 0.0F, 0.0F);
    work.ang.y = 0x200;
    draws("push v(4,5,6) s(1,1,1) c0 sphere clear pop");
}

/* ---- the colors ------------------------------------------------------------- */

TEST(each_attacks_color)
{
    int levels;

    setup();
    shape(SHAPE_SPHERE, 10.0F, 0.0F, 0.0F);
    for (levels = 0; levels < 0x100; levels += 0x25) {
        char expected[128];

        shapes[0].levels = (Uint8)levels;
        snprintf(expected, sizeof expected,
                 "push v(1,2,3) v(4,5,6) s(1,1,1) c%d sphere clear pop",
                 levels & SHAPE_ATTACK);
        draws(expected);
    }
}

/* ---- the kinds -------------------------------------------------------------- */

TEST(a_cylinder_stays_upright)
{
    setup();
    shape(SHAPE_CYLINDER, 10.0F, 30.0F, 99.0F);
    work.ang.x = 0x100;
    work.ang.y = 0x200;
    work.ang.z = 0x300;
    draws("push v(1,2,3) z768 x256 y512 v(4,5,6) y-512 x-256 z-768 "
          "s(1,3,1) c0 cylinder clear pop");
    shapes[0].flags |= SHAPE_TURN_YZX;
    draws("push v(1,2,3) y512 z768 x256 v(4,5,6) x-256 z-768 y-512 "
          "s(1,3,1) c0 cylinder clear pop");
}

TEST(a_cylinder_turned_only_about_y_keeps_it)
{
    setup();
    shape(SHAPE_CYLINDER, 10.0F, 30.0F, 0.0F);
    work.ang.y = 0x200;
    draws("push v(1,2,3) y512 v(4,5,6) s(1,3,1) c0 cylinder clear pop");
    work.ang.z = 1;
    draws("push v(1,2,3) z1 y512 v(4,5,6) y-512 z-1 s(1,3,1) c0 cylinder "
          "clear pop");
}

TEST(a_cylinder_in_the_world_or_unturned_undoes_nothing)
{
    static const Uint32 flags[] = {SHAPE_IN_WORLD, SHAPE_UNTURNED};
    int i;

    setup();
    work.ang.x = 0x100;
    for (i = 0; i < 2; i++) {
        shape(SHAPE_CYLINDER | flags[i], 10.0F, 30.0F, 0.0F);
        trace[0] = '\0';
        collision_draw(&record);
        CHECK(strstr(trace, "x-256") == NULL);
        CHECK(strstr(trace, "s(1,3,1) c0 cylinder") != NULL);
    }
}

TEST(a_turned_cylinder_takes_its_own_angles)
{
    setup();
    shape(SHAPE_CYLINDER2 | SHAPE_IN_WORLD, 10.0F, 20.0F, 0.0F);
    shapes[0].ang.x = 1;
    shapes[0].ang.y = 2;
    shapes[0].ang.z = 3;
    work.ang.x = 0x100;
    draws("push v(4,5,6) z3 x1 y2 s(1,2,1) c0 cylinder clear pop");
    shapes[0].flags |= SHAPE_TURN_YZX;
    draws("push v(4,5,6) y2 z3 x1 s(1,2,1) c0 cylinder clear pop");
    shapes[0].ang.x = shapes[0].ang.y = shapes[0].ang.z = 0;
    draws("push v(4,5,6) s(1,2,1) c0 cylinder clear pop");
}

TEST(a_capsule_is_a_tube_and_two_domes)
{
    setup();
    shape(SHAPE_CAPSULE | SHAPE_IN_WORLD, 10.0F, 40.0F, 0.0F);
    shapes[0].levels = 2;
    shapes[0].ang.x = 7;
    shapes[0].ang.z = 9;
    draws("push v(4,5,6) z9 x7 "
          "push s(1,4,1) c2 tube clear pop "
          "push t(0,40,0) s(1,1,1) c2 dome clear pop "
          "x32768 t(0,40,0) s(1,1,1) c2 dome clear pop");
    shapes[0].flags |= SHAPE_TURN_YZX;
    shapes[0].ang.y = 8;
    trace[0] = '\0';
    collision_draw(&record);
    CHECK(strncmp(trace, "push v(4,5,6) y8 z9 x7 push", 27) == 0);
}

TEST(a_box_turns_about_y_alone)
{
    setup();
    shape(SHAPE_RECTANGLE, 10.0F, 20.0F, 30.0F);
    shapes[0].ang.y = 0x40;
    shapes[0].ang.z = 0x50;
    work.ang.x = 0x100;
    work.ang.y = 0x200;
    work.ang.z = 0x300;
    draws("push v(1,2,3) z768 x256 y512 v(4,5,6) y-512 x-256 z-768 y512 "
          "y64 s(2,4,6) c0 cube clear pop");
    shapes[0].flags |= SHAPE_TURN_YZX;
    draws("push v(1,2,3) y512 z768 x256 v(4,5,6) x-256 z-768 y64 "
          "s(2,4,6) c0 cube clear pop");
    work.ang.x = work.ang.z = 0;
    draws("push v(1,2,3) y512 v(4,5,6) y64 s(2,4,6) c0 cube clear pop");
}

TEST(a_tilted_box_turns_about_y_then_z)
{
    setup();
    shape(SHAPE_RECTANGLE2, 10.0F, 20.0F, 30.0F);
    shapes[0].ang.y = 0x40;
    shapes[0].ang.z = 0x50;
    work.ang.z = 0x300;
    draws("push v(1,2,3) z768 v(4,5,6) z-768 y64 z80 s(2,4,6) c0 cube "
          "clear pop");
    shapes[0].flags |= SHAPE_TURN_YZX;
    work.ang.x = 0x100;
    draws("push v(1,2,3) z768 x256 v(4,5,6) x-256 z-768 y64 z80 s(2,4,6) "
          "c0 cube clear pop");
    shapes[0].flags |= SHAPE_UNTURNED;
    draws("push v(1,2,3) v(4,5,6) y64 z80 s(2,4,6) c0 cube clear pop");
}

TEST(a_wall_is_a_flat_box_with_an_arrow)
{
    setup();
    shape(SHAPE_WALL | SHAPE_IN_WORLD, 10.0F, 20.0F, 99.0F);
    shapes[0].ang.y = 0x40;
    shapes[0].levels = 1;
    draws("push v(4,5,6) y64 "
          "push t(0,0,10) s(0.1,0.1,2) c1 cube clear pop "
          "push t(0,0,20) x8192 t(0,0,-3) s(0.1,0.1,0.7) c1 cube clear pop "
          "push t(0,0,20) x-8192 t(0,0,-3) s(0.1,0.1,0.7) c1 cube clear pop "
          "s(2,4,0.1) c1 cube clear pop");
}

TEST(a_tilted_wall_undoes_its_tasks_tilt)
{
    setup();
    shape(SHAPE_WALL, 10.0F, 20.0F, 0.0F);
    work.ang.x = 0x100;
    work.ang.y = 0x200;
    trace[0] = '\0';
    collision_draw(&record);
    CHECK(strncmp(trace, "push v(1,2,3) x256 y512 v(4,5,6) y-512 x-256 y512 push",
                  54) == 0);
    shapes[0].flags |= SHAPE_TURN_YZX;
    trace[0] = '\0';
    collision_draw(&record);
    CHECK(strncmp(trace, "push v(1,2,3) y512 x256 v(4,5,6) x-256 push", 43) ==
          0);
    shapes[0].flags |= SHAPE_IN_WORLD;
    trace[0] = '\0';
    collision_draw(&record);
    CHECK(strncmp(trace, "push v(4,5,6) push", 18) == 0);
}

TEST(the_tables)
{
    CHECK_INT(ATTACK_COLORS, 4);
    CHECK_INT(sizeof collision_draw_colors / sizeof collision_draw_colors[0],
              4);
    CHECK_FLOAT(collision_draw_clear.a, 0.0F);
    CHECK_FLOAT(collision_draw_clear.r, 0.0F);
}
