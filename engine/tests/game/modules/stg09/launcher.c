/* modules/stg09/launcher.c: an unseen launcher that flings the player out */
#include "check.h"

#include "stg09/launcher.c"

#include "src/object/objects.h"

static struct player record;
static NJS_VECTOR line, rise;
static NJS_POINT3 puff;
static Float speed_given;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, 62510.0F);
    return leaves;
}

void collision_set_radius(struct collision_work *collision)
{
    say("radius %g;", collision->shapes->radius);
}

void player_fling(Uint8 player, Float speed, NJS_VECTOR *along)
{
    CHECK_INT(player, 0);
    speed_given = speed;
    line = *along;
    say("fling;");
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(scale, 5.0F);
    puff = *pos;
    rise = *speed;
    say("dust;");
}

void casino_draw_sphere(NJS_POINT3 *pos, Float radius)
{
    CHECK_FLOAT(radius, 3.0F);
    puff = *pos;
}

static void begin(void)
{
    world_begin();
    their_records[0].launch_steps = record.launch_steps = 0;
    place(&WORK->scl, 2.0F, 0.0F, 0.5F);
    memset(&WORK->ang, 0, sizeof WORK->ang);
    WORK->timer = 9;
    launcher_step(SELF);
    CHECK_INT(WORK->timer, 0);
}

TEST(it_flings_player_0_along_its_aim)
{
    begin();
    CHECK_LOG("radius 7;");
    WORK->collision->flags = 0;
    SELF->step(SELF);
    CHECK_LOG("%s", "");
    touch(WORK->collision, &players[1].task); /* whoever touched it */
    SELF->step(SELF);
    CHECK_LOG("fling;dust;");
    CHECK_FLOAT(speed_given, 2.0F);
    CHECK_VEC(line, 0.0F, 1.0F, 0.0F, 1e-6F);
    CHECK_VEC(puff, 10.0F, 35.0F, 30.0F, 1e-4F);
    CHECK_VEC(rise, 0.0F, 2.5F, 0.0F, 1e-5F);
    CHECK_INT(player_get(0)->launch_steps, 60);
    CHECK_INT(registers, 2);
    SELF->step(SELF); /* and again as long as it's touched */
    CHECK_LOG("fling;dust;");
}

TEST(it_leans_and_turns_its_aim)
{
    begin();
    WORK->scl.y = 10.0F;
    WORK->ang.y = 0x4000;
    touch(WORK->collision, &players[0].task);
    SELF->step(SELF);
    CHECK_VEC(line, 0.0F, 0.70711F, -0.70711F, 1e-4F);
    WORK->scl.y = 0.0F;
    WORK->ang.y = 0;
    WORK->ang.z = 0x4000;
    SELF->step(SELF);
    CHECK_VEC(line, -1.0F, 0.0F, 0.0F, 1e-5F);
    CHECK_VEC(puff, -5.0F, 20.0F, 30.0F, 1e-3F);
    CHECK_VEC(rise, -2.5F, 0.0F, 0.0F, 1e-4F);
}

TEST(the_editor_marks_its_aim)
{
    world_begin();
    WORK->collision = NULL;
    editing = TRUE;
    place(&WORK->scl, 2.0F, 10.0F, 0.5F);
    memset(&WORK->ang, 0, sizeof WORK->ang);
    launcher_step(SELF);
    CHECK_PTR(WORK->collision, NULL);
    world_log[0] = 0;
    SELF->step(SELF);
    CHECK(strstr(world_log, "utiage angle") != NULL);
    CHECK(strstr(world_log, "fling") == NULL);
    CHECK_PTR(drawn[0].what, &marker_cylinder_object);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[0].x, 0.7F, 0.0F, 0.0F, 1e-5F);
    CHECK_VEC(drawn[0].y, 0.0F, 1.0F, 0.0F, 1e-5F);
    CHECK_VEC(puff, 19.8995F, 29.8995F, 30.0F, 1e-3F);
    CHECK_INT(registers, 0);
    leaves = TRUE;
    SELF->step(SELF);
    CHECK_INT(draws, 1);
    SELF->step = NULL;
    launcher_step(SELF);
    CHECK_PTR(SELF->step, NULL);
}

/* the shape's own turn and flags, which the shipped shape never sets */
TEST(the_marker_turns_as_its_shape_does)
{
    struct collision_shape shape = launcher_shape[0];

    begin();
    draws = 0;
    shape.radius = shape.size_y = 10.0F;
    WORK->ang.x = 0x4000;
    WORK->ang.z = 0x4000;
    launcher_draw_shape(WORK, &shape, &WORK->pos); /* z last */
    CHECK_VEC(drawn[0].y, 0.0F, 0.0F, 1.0F, 1e-5F);
    CHECK_VEC(drawn[0].x, 0.0F, 1.0F, 0.0F, 1e-5F);
    shape.flags |= SHAPE_TURN_YZX;
    launcher_draw_shape(WORK, &shape, &WORK->pos);
    CHECK_VEC(drawn[1].y, 0.0F, 0.0F, 1.0F, 1e-5F);
    shape.flags |= SHAPE_UNTURNED;
    shape.ang.y = 0x4000;
    launcher_draw_shape(WORK, &shape, &WORK->pos);
    CHECK_VEC(drawn[2].x, 0.0F, 0.0F, -1.0F, 1e-5F);
    shape.flags &= ~SHAPE_TURN_YZX;
    shape.ang.x = 0x4000; /* y first, then x */
    launcher_draw_shape(WORK, &shape, &WORK->pos);
    CHECK_VEC(drawn[3].x, 0.0F, 1.0F, 0.0F, 1e-5F);
    CHECK_POPPED();
}
