/* modules/stg09/invisible.c: solid shapes only the set editor draws */
#include "check.h"

#include "stg09/invisible.c"

#include "src/object/objects.h"

static void (*const starts[3])(struct task *task) = {invisible_rectangle2_step,
                                                     invisible_cylinder2_step,
                                                     invisible_capsule_step};

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, 360010.0F);
    return leaves;
}

void collision_set_radius(struct collision_work *collision)
{
    say("radius;");
}

static void begin(int kind)
{
    world_begin();
    leaves = FALSE;
    draws = registers = 0;
    invisible_show = FALSE;
    WORK->collision = NULL;
    place(&WORK->scl, 20.0F, 30.0F, 40.0F);
    memset(&WORK->ang, 0, sizeof WORK->ang);
    starts[kind](SELF);
}

TEST(each_is_as_big_as_its_scale_says)
{
    static const Uint32 kinds[3] = {SHAPE_RECTANGLE2, SHAPE_CYLINDER2,
                                    SHAPE_CAPSULE};
    struct collision_shape *shape;
    int i;

    for (i = 0; i < 3; i++) {
        begin(i);
        CHECK_LOG("radius;");
        shape = WORK->collision->shapes;
        CHECK_INT(shape->flags, kinds[i] | SHAPE_NO_PUSH);
        CHECK_FLOAT(shape->radius, 20.0F);
        CHECK_FLOAT(shape->size_y, 30.0F);
        CHECK_FLOAT(shape->size_z, 40.0F);
        SELF->step(SELF);
        CHECK_INT(registers, 1);
        CHECK_INT(draws, 0);
        invisible_show = TRUE; /* nothing sets it */
        SELF->step(SELF);
        CHECK_INT(registers, 2);
        CHECK_INT(draws, i == 2 ? 3 : 1);
        leaves = TRUE;
        SELF->step(SELF);
        CHECK_INT(registers, 2);
        SELF->step = NULL;
        starts[i](SELF);
        CHECK_PTR(SELF->step, NULL);
    }
}

TEST(the_editor_draws_each)
{
    static void *const markers[3] = {
        marker_cube_object, &marker_cylinder_object, &marker_tube_object};
    int i;

    editing = TRUE;
    for (i = 0; i < 3; i++) {
        begin(i);
        CHECK_PTR(WORK->collision, NULL);
        SELF->step(SELF);
        CHECK(strstr(world_log, "-> angY ") != NULL);
        CHECK(strstr(world_log, i ? "-> height " : "-> sclZ ") != NULL);
        CHECK_INT(registers, 0);
        CHECK_PTR(drawn[0].what, markers[i]);
        CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
        CHECK_VEC(drawn[0].x, i ? 2.0F : 4.0F, 0.0F, 0.0F, 1e-5F);
        CHECK_VEC(drawn[0].y, 0.0F, i ? 3.0F : 6.0F, 0.0F, 1e-5F);
        CHECK_VEC(drawn[0].z, 0.0F, 0.0F, i ? 2.0F : 8.0F, 1e-5F);
    }
    /* the capsule's two domes, the second upside down */
    CHECK_INT(draws, 3);
    CHECK_PTR(drawn[1].what, &marker_dome_object);
    CHECK_VEC(drawn[1].at, 10.0F, 50.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[1].y, 0.0F, 2.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[2].at, 10.0F, -10.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[2].y, 0.0F, -2.0F, 0.0F, 1e-4F);
    CHECK_POPPED();
}

static struct collision_shape shape;

static void turn(void (*draw)(struct task_work *work,
                              struct collision_shape *shape, NJS_POINT3 *pos),
                 int flags)
{
    draws = 0;
    shape.flags = flags;
    shape.radius = shape.size_y = shape.size_z = 10.0F;
    draw(WORK, &shape, &WORK->pos);
}

TEST(a_box_turns_about_y_alone)
{
    begin(0);
    WORK->ang.x = WORK->ang.z = 0x1234;
    WORK->ang.y = 0x3000;
    shape.ang.y = 0x1000;
    turn(invisible_draw_rectangle2, 0);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -2.0F, 1e-4F);
    shape.ang.y = 0x4000;
    turn(invisible_draw_rectangle2, SHAPE_IN_WORLD);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -2.0F, 1e-4F);
    turn(invisible_draw_rectangle2, SHAPE_UNTURNED);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -2.0F, 1e-4F);
    shape.ang.z = 0x4000; /* z first */
    turn(invisible_draw_rectangle2, SHAPE_UNTURNED);
    CHECK_VEC(drawn[0].x, 0.0F, 2.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].y, 0.0F, 0.0F, 2.0F, 1e-4F);
    CHECK_POPPED();
}

TEST(the_others_turn_every_way)
{
    static void (*const draw[2])(
        struct task_work *work, struct collision_shape *shape,
        NJS_POINT3 *pos) = {invisible_draw_cylinder2, invisible_draw_capsule};
    int i, own;

    for (i = 0; i < 2; i++) {
        for (own = 0; own < 2; own++) {
            begin(1);
            memset(&shape, 0, sizeof shape);
            if (own) {
                shape.ang.x = shape.ang.y = 0x4000;
            } else {
                WORK->ang.x = WORK->ang.y = 0x4000;
            }
            turn(draw[i], 0); /* y, then x, then z */
            CHECK_VEC(drawn[0].x, 0.0F, 1.0F, 0.0F, 1e-4F);
            CHECK_VEC(drawn[0].y, 0.0F, 0.0F, 1.0F, 1e-4F);
            turn(draw[i], SHAPE_TURN_YZX); /* x, then z, then y */
            CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-4F);
            CHECK_VEC(drawn[0].y, 1.0F, 0.0F, 0.0F, 1e-4F);
            turn(draw[i], SHAPE_UNTURNED);
            CHECK_VEC(drawn[0].x, own ? 0.0F : 1.0F, own ? 1.0F : 0.0F, 0.0F,
                      1e-4F);
            turn(draw[i], SHAPE_TURN_YZX | SHAPE_IN_WORLD);
            CHECK_VEC(drawn[0].x, own ? 0.0F : 1.0F, 0.0F, own ? -1.0F : 0.0F,
                      1e-4F);
            memset(&shape, 0, sizeof shape);
            memset(&WORK->ang, 0, sizeof WORK->ang);
            if (own) {
                shape.ang.x = shape.ang.z = 0x4000;
            } else {
                WORK->ang.x = WORK->ang.z = 0x4000;
            }
            turn(draw[i], 0);
            CHECK_VEC(drawn[0].z, 1.0F, 0.0F, 0.0F, 1e-4F);
            turn(draw[i], SHAPE_TURN_YZX);
            CHECK_VEC(drawn[0].z, 1.0F, 0.0F, 0.0F, 1e-4F);
            CHECK_POPPED();
        }
    }
}
