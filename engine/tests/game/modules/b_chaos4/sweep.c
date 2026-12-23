/* modules/b_chaos4/sweep.c: Chaos 4 sweeps his stretched arm round */
#include "check.h"

#include "b_chaos4/sweep.c"

#include "modules/b_chaos4/chaos4.h"

/* the disc's arm: six joints, each 10 along x from the last */
#define JOINT {.pos = {10.0F, 0.0F, 0.0F}, .scl = {1.0F, 1.0F, 1.0F}}
NJS_OBJECT sweep_joint0 = JOINT, sweep_joint1 = JOINT, sweep_joint2 = JOINT;
NJS_OBJECT sweep_joint3 = JOINT, sweep_joint4 = JOINT, sweep_joint5 = JOINT;
static NJS_OBJECT hand, thumb;
NJS_OBJECT chaos4_body_arm = {.child = &hand, .sibling = &thumb};
static NJS_MOTION reach_motion = {.nbFrame = 12};
static NJS_ACTION reach_action = {.motion = &reach_motion};
static struct motion_entry entries[9];
static NJS_MATRIX stack[24];
static int trails;

void chaos_effect_trail(NJS_POINT3 *from, NJS_POINT3 *to, int count)
{
    CHECK_PTR(from, &boss_shapes[5].center);
    CHECK_PTR(to, from);
    CHECK_INT(count, 1);
    trails++;
}

static void begin(void)
{
    swamp_begin(BOSS_SWEEP);
    njInitMatrix(stack, 24, 0);
    entries[ACTION_REACH].action = &reach_action;
    chaos.motion.actions = entries;
    own.arm.stretch = 1.0F;
    trails = 0;
}

static int sweep_until(int submode)
{
    int steps = 0;

    do {
        chaos4_sweep(&boss_body, &boss_motion, &chaos);
        CHECK(++steps < 500);
    } while (boss_body.submode != submode);
    return steps;
}

TEST(he_reaches_out_and_draws_it_back)
{
    int i;

    begin();
    own.speed.x = 1.0F;
    roll_all(0.69F);
    CHECK_INT(sweep_until(SWEEP_REACH), 31);
    CHECK_LOG("shapes 1;ripple;sound 165;");
    CHECK_FLOAT(chaos.target.y, 20.0F);
    CHECK_INT(chaos.motion.wanted, ACTION_REACH);
    CHECK_FLOAT(own.speed.x, 0.0F);
    CHECK_FLOAT(own.speed.y, 0.0F);
    CHECK_INT(own.turn, TURN_PLAYER);
    chaos4_sweep(&boss_body, &boss_motion, &chaos);
    CHECK_INT(boss_body.submode, SWEEP_REACH);
    chaos.motion.current = ACTION_REACH;
    sweep_until(SWEEP_HOLD);
    chaos.motion.frame = 10.9F;
    chaos4_sweep(&boss_body, &boss_motion, &chaos);
    CHECK_INT(boss_body.submode, SWEEP_HOLD);
    chaos.motion.frame = 11.0F;
    chaos4_sweep(&boss_body, &boss_motion, &chaos);
    CHECK_LOG("sound 174;");
    CHECK_INT(own.draw, DRAW_ARM);
    CHECK_INT(own.turn, TURN_NONE);
    CHECK(hand.evalflags & NJD_EVAL_HIDE);
    CHECK(thumb.evalflags & NJD_EVAL_HIDE);
    for (i = 0; i < SWEEP_SPRINGS; i++) {
        CHECK_NEAR((Sint16)own.arm.spin[i].y, -910, 1);
    }
    CHECK_INT(trails, 35);
    CHECK_NEAR(sweep_until(SWEEP_SHRINK), 134, 1);
    CHECK_LOG("sound 174;");
    CHECK_NEAR((Sint16)own.arm.spin[4].z, -546, 1);
    motion_flags |= MOTION_HOLDING;
    CHECK_NEAR(sweep_until(SWEEP_END), 45, 1);
    CHECK_FLOAT(own.arm.stretch, 1.0F);
    CHECK_INT(own.draw, 0);
    CHECK(!(hand.evalflags & NJD_EVAL_HIDE));
    CHECK(!(motion_flags & MOTION_HOLDING));
    CHECK_INT(chaos.motion.wanted, ACTION_BACK);
    chaos.motion.current = ACTION_REST;
    chaos4_sweep(&boss_body, &boss_motion, &chaos);
    MODES(BOSS_SWIM, BOSS_SWEEP);
    CHECK_INT(boss_body.submode, SWEEP_START);
}

TEST(seven_steps_in_ten_leave_a_trail)
{
    begin();
    roll_all(0.71F);
    sweep_until(SWEEP_REACH);
    CHECK_INT(trails, 0);
}

TEST(his_joints_swing_on_springs)
{
    begin();
    own.arm.kick = SWEEP_SPRINGS; /* no kick */
    own.arm.turn[2].y = 1000;
    own.arm.spin[2].y = 200;
    chaos4_sweep_draw(&boss_body);
    CHECK_INT(own.arm.spin[2].y, 184); /* 200 * 0.97 - 1000 * 0.01 */
    CHECK_INT(own.arm.turn[2].y, 1184);
    CHECK_INT(own.arm.turn[1].y, 0);
}

TEST(a_kick_runs_along_his_joints_once)
{
    int i;

    begin();
    chaos4_sweep_draw(&boss_body);
    CHECK_INT(own.arm.kick, 1);
    CHECK_NEAR(own.arm.spin[0].y, 1820, 1);
    CHECK_INT(own.arm.spin[1].y, 0);
    for (i = 0; i < 4; i++) {
        CHECK_INT(own.arm.kick, 1);
        chaos4_sweep_draw(&boss_body);
    }
    CHECK_INT(own.arm.kick, 2);
    for (i = 0; i < 40; i++) {
        chaos4_sweep_draw(&boss_body);
    }
    CHECK_INT(own.arm.kick, SWEEP_SPRINGS);
}

TEST(his_shapes_go_out_along_the_arm)
{
    NJS_VECTOR way;
    Float out;

    begin();
    boss_points[7].pos.x = 3.0F;
    boss_points[7].pos.y = 4.0F;
    boss_points[7].pos.z = 5.0F;
    chaos4_sweep_shapes(&boss_body);
    CHECK_FLOAT(boss_shapes[4].center.x, 0.0F); /* the arm isn't out */
    own.draw = DRAW_ARM;
    chaos4_sweep_shapes(&boss_body);
    VECTOR_DIFF(&way, &boss_shapes[4].center, &boss_points[7].pos);
    out = njSqrt(VECTOR_SQUARED(&way));
    CHECK_NEAR(out, 50.0F, 0.01F);
    VECTOR_DIFF(&way, &boss_shapes[5].center, &boss_points[7].pos);
    CHECK_NEAR(njSqrt(VECTOR_SQUARED(&way)), 60.0F, 0.01F);
    own.arm.stretch = 3.0F;
    chaos4_sweep_shapes(&boss_body);
    VECTOR_DIFF(&way, &boss_shapes[5].center, &boss_points[7].pos);
    CHECK_NEAR(njSqrt(VECTOR_SQUARED(&way)), 180.0F, 0.05F);
}
