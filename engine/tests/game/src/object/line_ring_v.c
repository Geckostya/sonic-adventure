/* src/object/line_ring_v.c: a switch that drops rings up a quarter circle
 * and then a line */
#include "check.h"

#include "object/line_ring_v.c"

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

Float njRoundOff(Float n)
{
    return (Float)(int)(n < 0.0F ? n - 0.5F : n + 0.5F);
}

#define MOTION ((struct line_ring_v_motion *)SELF->motion)
#define AT(i) (MADE(i)->body.work.pos)

static void begin(Float radius, Float height, Float space)
{
    world_begin();
    WORK->ang.x = 0x1234;
    WORK->ang.z = 5;
    place(&WORK->scl, radius - RADIUS_BASE, height, space - SPACE_BASE);
    line_ring_v_init(SELF);
    CHECK_PTR(SELF->step, line_ring_v_step);
    CHECK_INT(WORK->ang.z, 0);
}

static void step(int steps)
{
    while (steps-- > 0) {
        SELF->step(SELF);
    }
}

TEST(measures_its_arc)
{
    begin(100.0F, 50.0F, 40.0F);
    CHECK_FLOAT(MOTION->radius, 100.0F);
    CHECK_FLOAT(MOTION->space, 40.0F);
    CHECK_NEAR(VARS(WORK)->arc, 157.08F, 0.01F);
    CHECK_NEAR(MOTION->step, 16384.0F * 40.0F / 157.08F, 1);
    CHECK_FLOAT(WORK->scl.y, 50.0F);
}

TEST(holds_its_sizes_to_their_least)
{
    begin(-50.0F, -10.0F, 0.0F);
    CHECK_FLOAT(MOTION->radius, 10.0F);
    CHECK_FLOAT(MOTION->space, 10.0F);
    CHECK_FLOAT(WORK->scl.y, 0.0F);
}

TEST(a_long_line_shortens_to_30_rings)
{
    begin(100.0F, 5000.0F, 10.0F);
    /* 17 rings on the arc run 12.92 past it. the rest of the 30 follow */
    CHECK_NEAR(WORK->scl.y, 130.0F + 12.92F, 0.01F);
    CHECK_FLOAT(MOTION->space, 10.0F);
}

/* the arc's rings and the line's together, at the limit and by it */
TEST(the_count_at_the_limit)
{
    begin(100.0F, 140.0F, 10.0F); /* 17 and 13 */
    CHECK_FLOAT(WORK->scl.y, 140.0F);
    begin(300.0F, 90.0F, 15.7F); /* 31 on the arc */
    CHECK_FLOAT(WORK->scl.y, 0.0F);
    CHECK_NEAR(MOTION->space, 471.24F / 30.0F, 0.01F);
    begin(300.0F, 0.0F, 16.25F); /* 30 */
    CHECK_FLOAT(MOTION->space, 16.25F);
}

TEST(a_ring_every_4_steps_and_its_ends)
{
    int i;

    begin(100.0F, 60.0F, 30.0F);
    WORK->ang.y = 0x2000;
    on = TRUE;
    step(1);
    for (i = 0; i < 3; i++) {
        step(3);
        CHECK_INT(made, 1 + i);
        step(1);
        CHECK_INT(made, 2 + i);
    }
    /* just the arc's length is still on it */
    VARS(WORK)->distance = just_before(VARS(WORK)->arc, 30.0F);
    step(4);
    CHECK_INT(WORK->mode, LINE_RING_V_ARC);
    step(4);
    CHECK_INT(WORK->mode, LINE_RING_V_LINE);
    CHECK_VEC(MOTION->next, 10.0F + 70.711F, 150.0F, 30.0F - 70.711F, 0.02F);
    made = 1;
    VARS(WORK)->distance = just_before(60.0F, 30.0F);
    for (i = 0; i < 2; i++) {
        CHECK_INT(WORK->mode, LINE_RING_V_LINE);
        step(3);
        CHECK_INT(made, 1 + i);
        step(1);
        CHECK_INT(made, 2 + i);
    }
    CHECK_INT(WORK->mode, LINE_RING_V_LIE);
}

/* a long arc widens the space, but not the turn from ring to ring, which
 * still holds the old space. so the rings stop part of the way up */
TEST(a_long_arc_widens_the_space_alone)
{
    int i;

    begin(300.0F, 90.0F, 10.0F);
    CHECK_NEAR(MOTION->space, 471.24F / 30.0F, 0.01F);
    CHECK_FLOAT(WORK->scl.y, 0.0F);
    CHECK_NEAR(MOTION->step, 16384.0F * 10.0F / 471.24F, 1);
    on = TRUE;
    step(1);
    for (i = 0; WORK->mode == LINE_RING_V_ARC; i++) {
        CHECK(i < 200);
        step(1);
    }
    CHECK(made - 1 >= 30 && made - 1 <= 31);
    CHECK(MOTION->ang < -0x4000 + 11000); /* of the quarter's 16384 */
}

TEST(drops_rings_up_the_arc_then_the_line)
{
    Float up;

    begin(100.0F, 60.0F, 157.08F / 2.0F); /* half the arc apart */
    step(5);
    CHECK_INT(WORK->mode, LINE_RING_V_WAIT);
    CHECK_INT(asked, 0x34);
    on = TRUE;
    step(1);
    CHECK_INT(WORK->mode, LINE_RING_V_ARC);
    step(3);
    CHECK_INT(made, 1);
    step(1);
    CHECK_INT(made, 2);
    CHECK_PTR(MADE(0)->task.step, ring_step);
    CHECK_VEC(AT(0), 10.0F, 20.0F, 30.0F, 0.01F); /* at its foot */
    CHECK_VEC(sparkle_at, AT(0).x, AT(0).y, AT(0).z, 0.0F);
    step(4);
    CHECK_VEC(AT(1), 80.71F, 49.29F, 30.0F, 0.05F); /* half way round */
    VARS(WORK)->distance += 1.0F; /* past the rounding */
    if (WORK->mode == LINE_RING_V_ARC) {
        step(4);
        CHECK_VEC(AT(2), 110.0F, 120.0F, 30.0F, 0.1F);
    }
    CHECK_INT(WORK->mode, LINE_RING_V_LINE);
    up = MOTION->next.y;
    CHECK_NEAR(MOTION->next.x, 110.0F, 1.0e-3F);
    CHECK(up >= 120.0F && up < 200.0F);
    made = 1;
    step(4);
    CHECK_VEC(AT(0), 110.0F, up, 30.0F, 1.0e-3F);
    CHECK_NEAR(MOTION->next.y, up + 78.54F, 0.01F);
    CHECK_VEC(sparkle_at, 110.0F, up, 30.0F, 1.0e-3F);
    CHECK_INT(WORK->mode, LINE_RING_V_LIE);
}

TEST(a_turned_arc_faces_its_angle)
{
    begin(100.0F, 60.0F, 100.0F);
    WORK->ang.y = 0x4000;
    on = TRUE;
    step(1 + 8);
    CHECK_NEAR(AT(1).x, 10.0F, 0.01F);
    CHECK(AT(1).z < -50.0F);
    step(4);
    if (WORK->mode == LINE_RING_V_LINE) {
        CHECK_NEAR(MOTION->next.z, -70.0F, 0.01F);
    }
}

TEST(a_ring_not_made_makes_no_sparkle)
{
    begin(100.0F, 60.0F, 100.0F);
    on = TRUE;
    step(1);
    no_tasks = TRUE;
    step(4);
    CHECK_INT(sparkles, 0);
    CHECK_FLOAT(VARS(WORK)->distance, 100.0F);
    WORK->mode = LINE_RING_V_LINE;
    step(4);
    CHECK_INT(sparkles, 0);
    CHECK_FLOAT(VARS(WORK)->distance, 200.0F);
}

TEST(the_rings_lie_600_steps)
{
    begin(100.0F, 60.0F, 100.0F);
    WORK->mode = LINE_RING_V_LIE;
    SELF->child = &MADE(0)->task;
    step(LIE_STEPS);
    CHECK_INT(WORK->mode, LINE_RING_V_LIE);
    step(1);
    CHECK_INT(WORK->mode, LINE_RING_V_RESET);
    CHECK_INT(WORK->timer, 0);
    world_log[0] = 0;
    step(1);
    CHECK_LOG("destroy children;");
    CHECK_INT(WORK->mode, LINE_RING_V_WAIT);
    WORK->mode = LINE_RING_V_LIE; /* with none left */
    step(1);
    CHECK_INT(WORK->mode, LINE_RING_V_RESET);
}

TEST(leaves_and_is_destroyed)
{
    begin(100.0F, 60.0F, 100.0F);
    leaves = TRUE;
    on = TRUE;
    step(1);
    CHECK_INT(WORK->mode, LINE_RING_V_WAIT);
    SELF->destructor(SELF);
    CHECK_LOG("destroy children;");
}

TEST(the_editor_marks_the_places)
{
    begin(100.0F, 100.0F, 60.0F);
    editing = TRUE;
    step(1);
    CHECK_LOG("print %d <- Switch ID;print %d -> R LENGTH;"
              "print %d -> Y LENGTH;print %d -> RING INTERVAL;",
              EDITOR_ROW_ANG_X, EDITOR_ROW_SCL_X, EDITOR_ROW_SCL_Y,
              EDITOR_ROW_SCL_Z);
    /* the arc's at 0, 60 and 120, the line's 22.92 and 82.92 up */
    CHECK_INT(draws, 5);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.01F);
    CHECK_VEC(drawn[1].at,
              10.0F + (100.0F * njCos(NJM_DEG_ANG(-90) + MOTION->step)),
              120.0F + (100.0F * njSin(NJM_DEG_ANG(-90) + MOTION->step)), 30.0F,
              0.01F);
    CHECK_VEC(drawn[3].at, 110.0F, 142.92F, 30.0F, 0.02F);
    CHECK_VEC(drawn[4].at, 110.0F, 202.92F, 30.0F, 0.02F);
    editing = FALSE;
    edit_mode = 1;
    WORK->ang.y = 0x4000;
    step(1);
    CHECK_INT(draws, 10);
    CHECK_VEC(drawn[8].at, 10.0F, 142.92F, -70.0F, 0.02F);
    CHECK_LOG("%s", "");
    CHECK_POPPED();
    /* a place just at the arc's end, or the line's, has no marker */
    MOTION->space = VARS(WORK)->arc;
    WORK->scl.y = MOTION->space;
    draws = 0;
    line_ring_v_draw(SELF);
    CHECK_INT(draws, 2);
}
