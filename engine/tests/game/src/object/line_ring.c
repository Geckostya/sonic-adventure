/* src/object/line_ring.c: a switch that drops rings along a line */
#include "check.h"

#include "object/line_ring.c"

#include "src/object/objects.h"

static Bool on;
static Uint32 asked;
static NJS_POINT3 sparkle_at;
static int sparkles;

Bool switch_is_on(Uint32 id)
{
    asked = id;
    return on;
}

void sparkle_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale, Angle spin)
{
    sparkle_at = *pos;
    sparkles++;
    CHECK_VEC(*speed, 0.0F, 0.05F, 0.0F, 0.0F);
    CHECK_FLOAT(scale, 0.8F);
    CHECK_INT(spin, NJM_DEG_ANG(5));
}

#define MOTION ((struct line_ring_motion *)SELF->motion)
#define AT(i) (MADE(i)->body.work.pos)

static void begin(Float across, Float up, Float space)
{
    world_begin();
    WORK->ang.x = 0x1234;
    WORK->ang.z = 5;
    place(&WORK->scl, across, up, space);
    line_ring_init(SELF);
    CHECK_PTR(SELF->step, line_ring_step);
    CHECK_INT(WORK->ang.z, 0);
}

static void step(int steps)
{
    while (steps-- > 0) {
        SELF->step(SELF);
    }
}

TEST(measures_its_line)
{
    begin(100.0F, 0.0F, 0.0F);
    CHECK_INT(VARS(WORK)->count, 6);
    CHECK_VEC(MOTION->step, 20.0F, 0.0F, 0.0F, 1.0e-4F);
    begin(30.0F, 40.0F, 5.0F); /* 50 long, 25 apart */
    CHECK_INT(VARS(WORK)->count, 3);
    CHECK_VEC(MOTION->step, 15.0F, 20.0F, 0.0F, 1.0e-3F);
    WORK->ang.y = 0x4000;
    line_ring_measure(SELF);
    CHECK_VEC(MOTION->step, 0.0F, 20.0F, 15.0F, 1.0e-3F);
}

TEST(holds_the_space_and_count_to_their_limits)
{
    begin(10.0F, 0.0F, -100.0F);
    CHECK_VEC(MOTION->step, 2.0F, 0.0F, 0.0F, 1.0e-5F);
    CHECK_INT(VARS(WORK)->count, 6);
    begin(560.0F, 0.0F, 0.0F);
    CHECK_INT(VARS(WORK)->count, 29);
    begin(580.0F, 0.0F, 0.0F);
    CHECK_INT(VARS(WORK)->count, 30);
    begin(9000.0F, 0.0F, 0.0F);
    CHECK_INT(VARS(WORK)->count, 30);
}

TEST(waits_for_its_switch)
{
    begin(40.0F, 0.0F, 0.0F);
    step(10);
    CHECK_INT(WORK->mode, LINE_RING_WAIT);
    CHECK_INT(asked, 0x34);
    CHECK_LOG("%s", "");
    on = TRUE;
    step(1);
    CHECK_INT(WORK->mode, LINE_RING_DROP);
    CHECK_VEC(MOTION->next, 10.0F, 20.0F, 30.0F, 0.0F);
}

TEST(drops_a_ring_every_4_steps)
{
    int i;

    begin(40.0F, 0.0F, 0.0F); /* 3 rings */
    on = TRUE;
    step(1);
    for (i = 0; i < 3; i++) {
        step(3);
        CHECK_INT(made, 1 + i);
        step(1);
        CHECK_INT(made, 2 + i);
        CHECK_PTR(MADE(i)->task.step, ring_step);
        CHECK_VEC(AT(i), 10.0F + (20.0F * (Float)i), 20.0F, 30.0F, 1.0e-3F);
        CHECK_VEC(sparkle_at, AT(i).x, AT(i).y, AT(i).z, 0.0F);
    }
    CHECK_INT(WORK->mode, LINE_RING_DROP);
    step(4);
    CHECK_INT(WORK->mode, LINE_RING_LIE);
    CHECK_INT(made, 4);
    CHECK_INT(sparkles, 3);
}

TEST(drops_them_along_a_slope)
{
    begin(30.0F, 40.0F, 5.0F); /* 25 apart */
    WORK->ang.y = 0x4000;
    line_ring_measure(SELF);
    on = TRUE;
    step(1 + 12);
    CHECK_INT(made, 4);
    CHECK_VEC(AT(1), 10.0F, 40.0F, 45.0F, 0.01F);
    CHECK_VEC(AT(2), 10.0F, 60.0F, 60.0F, 0.01F);
}

/* with no task for a ring, the next one drops in its place */
TEST(a_ring_not_made_leaves_the_place_as_it_was)
{
    begin(40.0F, 0.0F, 0.0F);
    on = TRUE;
    step(1);
    no_tasks = TRUE;
    step(4);
    CHECK_INT(sparkles, 1);
    CHECK_INT(VARS(WORK)->dropped, 1);
    no_tasks = FALSE;
    step(4);
    CHECK_VEC(AT(0), 10.0F, 20.0F, 30.0F, 0.0F);
}

TEST(the_rings_lie_600_steps)
{
    begin(0.0F, 10.0F, 0.0F); /* one ring */
    on = TRUE;
    step(1 + 8);
    CHECK_INT(WORK->mode, LINE_RING_LIE);
    step(LIE_STEPS);
    CHECK_INT(WORK->mode, LINE_RING_LIE);
    step(1);
    CHECK_INT(WORK->mode, LINE_RING_RESET);
    world_log[0] = 0;
    step(1);
    CHECK_LOG("destroy children;");
    CHECK_INT(WORK->mode, LINE_RING_WAIT);
    step(1); /* the switch is still on, so it goes again */
    CHECK_INT(WORK->mode, LINE_RING_DROP);
    CHECK_INT(VARS(WORK)->dropped, 0);
}

TEST(resets_once_every_ring_is_taken)
{
    begin(0.0F, 10.0F, 0.0F);
    on = TRUE;
    step(1 + 8);
    SELF->child = NULL;
    step(1);
    CHECK_INT(WORK->mode, LINE_RING_RESET);
    CHECK_INT(WORK->timer, 0);
}

TEST(leaves_and_is_destroyed)
{
    begin(40.0F, 0.0F, 0.0F);
    leaves = TRUE;
    on = TRUE;
    step(1);
    CHECK_INT(WORK->mode, LINE_RING_WAIT);
    SELF->destructor(SELF);
    CHECK_LOG("destroy children;");
}

TEST(the_editor_marks_the_line)
{
    begin(40.0F, 0.0F, 0.0F);
    editing = TRUE;
    WORK->scl.x = 60.0F; /* it measures again */
    step(1);
    CHECK_LOG("print %d <- SWITCH ID;print %d -> X LENGTH;"
              "print %d -> Y LENGTH;print %d -> RING INTERVAL;",
              EDITOR_ROW_ANG_X, EDITOR_ROW_SCL_X, EDITOR_ROW_SCL_Y,
              EDITOR_ROW_SCL_Z);
    CHECK_INT(draws, 4);
    CHECK_PTR(drawn[0].what, &marker_object);
    CHECK_VEC(drawn[3].at, 70.0F, 20.0F, 30.0F, 1.0e-3F);
    CHECK_NEAR(drawn[3].x.x, 0.3F, 1.0e-6F);
    editing = FALSE;
    step(1);
    CHECK_INT(draws, 4);
    edit_mode = 1; /* another object in the editor's hands */
    step(1);
    CHECK_INT(draws, 8);
    CHECK_LOG("%s", "");
    CHECK_POPPED();
}
