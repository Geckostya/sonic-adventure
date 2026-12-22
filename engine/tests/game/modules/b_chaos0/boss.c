/* modules/b_chaos0/boss.c: Chaos 0's modes, each run alone */
#include "check.h"

#include "b_chaos0/boss.c"

#include "modules/b_chaos0/fight.h"

static int row_set = -2; /* the shapes last asked for */
static int wobbles, trails, gathers, deforms, blinks, blinked;
static struct deform deform;

void chaos0_set_shapes(struct task_work *work, int row)
{
    CHECK_PTR(work, &boss_body);
    row_set = row;
}

void chaos0_wobble_push(Float push)
{
    CHECK(push > 0.0F);
    wobbles++;
}

void chaos0_blink(int frames)
{
    blinks++;
    blinked = frames;
}

void chaos_effect_trail(NJS_POINT3 *from, NJS_POINT3 *to, int count)
{
    CHECK(from != to);
    (void)count;
    trails++;
}

void chaos_effect_gather(NJS_POINT3 *pos, int count)
{
    CHECK_PTR(pos, &chaos0_hands[1]);
    CHECK_INT(count, 0);
    gathers++;
}

void deform_step(struct deform *given)
{
    CHECK_PTR(given, &deform);
    CHECK_INT(given->mode, DEFORM_RESTORE);
    deforms++;
}

void blob_place(struct task_work *work, int unused, int count)
{
    (void)unused;
    CHECK_PTR(work, &boss_body);
    say("blobs %d;", count);
}

void chaos_puddle_deform(struct task_work *work, struct chaos *record,
                         NJS_OBJECT *object)
{
    CHECK_PTR(work, &boss_body);
    CHECK_PTR(object, &chaos_puddle);
    say("puddle %d;", record->puddle_mode);
}

#define RUN(function) function(&boss_body, &boss_motion, &chaos)
#define MODES(next, back)                                                      \
    do {                                                                       \
        CHECK_INT(boss_next_mode, next);                                       \
        CHECK_INT(boss_return_mode, back);                                     \
    } while (0)

static void begin(int mode)
{
    fight_begin();
    memset(&deform, 0, sizeof deform);
    body_deform = &deform;
    boss_body.mode = boss_next_mode = mode;
    row_set = -2;
    wobbles = trails = gathers = deforms = blinks = blinked = 0;
    brain_shown = 1;
}

/* ---- the walk ------------------------------------------------------------ */

static void walk_begin(void)
{
    begin(BOSS_WALK);
    boss_attack_checks = 9;
    chaos.steps = 1;
    chaos.motion.current = ACTION_STAND;
    RUN(chaos0_walk);
    CHECK_INT(row_set, SHAPES_FORMED);
    CHECK_INT(boss_attack_checks, 0);
    CHECK_INT(chaos.motion.wanted, ACTION_WALK);
    CHECK_INT(boss_body.submode, 1);
    chaos.motion.current = ACTION_WALK;
    RUN(chaos0_walk);
    CHECK_INT(boss_body.submode, 2);
    CHECK_FLOAT(boss_body.pos.x, 0.0F);
}

TEST(he_walks_a_flat_floor)
{
    int i;

    walk_begin();
    CHECK(chaos.flags & CHAOS0_CAN_ATTACK);
    for (i = 0; i < 10; i++) {
        RUN(chaos0_walk);
    }
    CHECK_NEAR(boss_body.pos.x, 6.0F, 1e-4F);
    CHECK_NEAR(chaos_travel, 6.0F, 1e-4F);
    CHECK_INT(faced, 11);
    CHECK_LOG("");
    boss_body.ang.y = 0x4000;
    RUN(chaos0_walk);
    CHECK_NEAR(boss_body.pos.z, 0.6F, 1e-4F);
    chaos.steps = 0x300; /* every 256th step he splashes */
    RUN(chaos0_walk);
    CHECK_LOG("splash 8 0.5 1;");
    CHECK_INT(wobbles, 1);
}

TEST(his_walk_sloshes_every_31_steps)
{
    int i;

    walk_begin(); /* two steps of it */
    for (i = 0; i < 28; i++) {
        RUN(chaos0_walk);
    }
    CHECK_LOG("");
    RUN(chaos0_walk);
    CHECK_LOG("sound 2cd;");
    for (i = 0; i < 30; i++) {
        RUN(chaos0_walk);
    }
    CHECK_LOG("");
    RUN(chaos0_walk);
    CHECK_LOG("sound 2cd;");
}

TEST(he_falls_off_a_drop_of_more_than_1)
{
    int i;

    walk_begin();
    boss_body.pos.y = 1.0F; /* 1 over the floor, he steps down */
    RUN(chaos0_walk);
    CHECK_INT(boss_body.submode, 2);
    CHECK_FLOAT(boss_body.pos.y, 0.0F);
    boss_body.pos.y = 3.0F;
    RUN(chaos0_walk);
    CHECK_INT(boss_body.submode, 3);
    CHECK(!(chaos.flags & CHAOS0_CAN_ATTACK));
    CHECK_FLOAT(boss_body.pos.y, 3.0F);
    RUN(chaos0_walk);
    CHECK_NEAR(boss_body.pos.y, 2.9F, 1e-5F);
    RUN(chaos0_walk);
    CHECK_NEAR(boss_body.pos.y, 2.7F, 1e-5F);
    for (i = 0; i < 5; i++) { /* 2.4, 2.0, 1.5, 0.9, 0.2 */
        RUN(chaos0_walk);
    }
    CHECK_NEAR(boss_body.pos.y, 0.2F, 1e-4F);
    CHECK_INT(boss_body.submode, 3);
    CHECK_LOG("");
    RUN(chaos0_walk);
    CHECK_FLOAT(boss_body.pos.y, 0.0F);
    CHECK_INT(boss_body.submode, 2);
    CHECK_LOG("splash 8 1 0;");
}

TEST(he_climbs_what_rises_ahead_in_6_steps)
{
    int i;

    walk_begin();
    floor_edge = 4.0F;
    floor_far = 1.0F; /* no more than 1, he just walks up it */
    RUN(chaos0_walk);
    CHECK_INT(boss_body.submode, 2);
    floor_far = 12.0F;
    RUN(chaos0_walk);
    CHECK_INT(boss_body.submode, 4);
    CHECK_INT(boss_body.timer, 6);
    CHECK_FLOAT(boss_motion.speed.y, 2.0F);
    CHECK(!(chaos.flags & CHAOS0_CAN_ATTACK));
    for (i = 0; i < 5; i++) {
        RUN(chaos0_walk);
    }
    CHECK_FLOAT(boss_body.pos.y, 10.0F);
    RUN(chaos0_walk);
    CHECK_FLOAT(boss_body.pos.y, 12.0F);
    CHECK_INT(boss_body.submode, 2);
}

TEST(no_floor_counts_as_one_at_0)
{
    walk_begin();
    floor_near = floor_far = -50.0F;
    RUN(chaos0_walk);
    CHECK_INT(boss_body.submode, 2);
    CHECK_FLOAT(boss_body.pos.y, 0.0F);
}

/* ---- the punch ----------------------------------------------------------- */

static void punch(void)
{
    chaos0_punch(&boss_body, &chaos, &chaos.motion);
}

/* to the end of the wind-up, height up */
static void wind_up(Float height, int repeats)
{
    begin(BOSS_PUNCH);
    boss_return_mode = BOSS_WALK;
    boss_repeats = repeats;
    boss_body.pos.y = height;
    chaos.flags = CHAOS0_STRIKING;
    punch();
    CHECK_INT(row_set, SHAPES_PUNCH);
    CHECK_INT(boss_body.submode, 2);
    CHECK_INT(chaos.motion.wanted, ACTION_WIND_UP);
    CHECK(!(chaos.flags & CHAOS0_STRIKING));
    motion_flags |= MOTION_ENDED; /* of another action, it doesn't count */
    punch();
    CHECK_INT(boss_body.submode, 2);
    chaos.motion.current = ACTION_STRETCH;
    punch();
    CHECK_INT(boss_body.submode, 3);
    CHECK(motion_flags & MOTION_HOLDING);
    CHECK_LOG("flash;sound 14d;");
}

TEST(his_punch_aims_waits_and_reaches_him)
{
    int i;

    wind_up(0.0F, 1);
    CHECK_INT(boss_body.timer, 30);
    hero.pos.y = 100.0F;
    punch();
    CHECK_INT(chaos.pitch & 0xffff, 0xe000);
    CHECK_NEAR(chaos.reach, 141.42136F, 1e-3F);
    hero.pos.y = 0.0F;
    for (i = 1; i < 29; i++) {
        punch();
    }
    CHECK_INT(boss_body.submode, 3);
    /* 25 on the console, whose 30 * 0.2 is a bit under 6 */
    CHECK_INT(gathers, AIM_UNTIL < 6.0F ? 25 : 24);
    CHECK_FLOAT(chaos.reach, 100.0F);
    punch();
    CHECK_INT(boss_body.submode, 4);
    CHECK(chaos.flags & CHAOS0_STRIKING);
    CHECK_LOG("splash 10 0.5 2;sound 14e;");
    CHECK_FLOAT(chaos.motion.pace, 0.0F);
    motion_flags |= MOTION_ENDED;
    chaos.motion.current = ACTION_STRETCHED;
    punch();
    CHECK(chaos.figures & FIGURE_STRETCH);
    CHECK(chaos0_punch_hand.evalflags & NJD_EVAL_HIDE);
    CHECK_NEAR(chaos.motion.pace, 35.0F / 1200.0F, 1e-6F);
    for (i = 1; i < 34; i++) {
        punch();
    }
    CHECK_INT(boss_body.submode, 4);
    punch();
    CHECK_INT(boss_body.submode, 5);
    CHECK_FLOAT(chaos.motion.pace, 1.0F);
    CHECK_INT(trails, 35);
    for (i = 0; i < 34; i++) {
        punch();
    }
    CHECK_INT(boss_body.submode, 5);
    punch();
    CHECK_INT(boss_body.submode, 6);
    CHECK_FLOAT(chaos.motion.pace, 0.0F);
    CHECK(!(chaos.figures & FIGURE_STRETCH));
    CHECK(!(chaos0_punch_hand.evalflags & NJD_EVAL_HIDE));
    punch();
    CHECK_INT(boss_body.submode, MODE_DONE);
    MODES(BOSS_WALK, BOSS_PUNCH);
    CHECK_INT(boss_last_mode, BOSS_PUNCH);
    CHECK(!(chaos.flags & CHAOS0_STRIKING));
    CHECK_FLOAT(chaos0_punch_arm.scl[0], 1.0F);
}

TEST(his_punches_repeat)
{
    wind_up(0.0F, 3);
    boss_body.submode = 6;
    punch();
    CHECK_INT(boss_body.submode, 1);
    CHECK_INT(boss_repeats, 2);
    MODES(BOSS_PUNCH, BOSS_WALK);
    boss_body.submode = 6;
    punch();
    CHECK_INT(boss_body.submode, 1);
    boss_body.submode = 6;
    punch();
    CHECK_INT(boss_body.submode, MODE_DONE);
}

TEST(on_a_pole_he_strikes_sooner_and_faster)
{
    int i;

    wind_up(60.0F, 1); /* 60 is no pole yet */
    CHECK_INT(boss_body.timer, 30);
    wind_up(130.0F, 1);
    CHECK_INT(boss_body.timer, 15);
    hero.pos.y = 130.0F;
    for (i = 0; i < 15; i++) {
        punch();
    }
    CHECK_INT(boss_body.submode, 4);
    CHECK_NEAR(stretch_step, 1.5F * 35.0F / 1200.0F, 1e-6F);
}

/* ---- the spin ------------------------------------------------------------ */

TEST(he_spins_up_chases_and_slows)
{
    int i;

    begin(BOSS_SPIN);
    boss_body.pos.y = 1.0F;
    chaos0_body_object.ang[1] = 0;
    RUN(chaos0_spin);
    CHECK_INT(row_set, SHAPES_SPIN);
    CHECK_INT(boss_body.submode, 1);
    CHECK_INT(whirls, 0);
    motion_flags |= MOTION_HOLDING;
    RUN(chaos0_spin);
    CHECK_INT(boss_body.submode, 2);
    CHECK_INT(whirls, 1);
    RUN(chaos0_spin);
    CHECK_INT(chaos0_body_object.ang[1], 1838);
    CHECK_NEAR(chaos.motion.pace, 0.04F, 1e-6F);
    CHECK_NEAR(chaos0_other_arm.scl[0], 1.14F, 1e-5F);
    CHECK_NEAR(chaos0_punch_arm.scl[0], 1.14F, 1e-5F);
    CHECK_NEAR(chaos0_other_hand.scl[0], 1.0F / 1.14F, 1e-5F);
    CHECK_NEAR(boss_shapes[SHAPE_AROUND].radius, 11.4F, 1e-4F);
    for (i = 1; i < 50; i++) {
        RUN(chaos0_spin);
    }
    CHECK_INT(boss_body.submode, 2);
    RUN(chaos0_spin); /* 1820 + 51 * 18 passes 2730 */
    CHECK_INT(boss_body.submode, 3);
    CHECK_FLOAT(chaos.motion.pace, 1.0F);
    CHECK_FLOAT(boss_shapes[SHAPE_AROUND].radius, 45.0F);
    RUN(chaos0_spin);
    CHECK_NEAR(boss_body.pos.x, 0.6F, 1e-5F);
    CHECK_NEAR(boss_body.pos.y, 0.85F, 1e-5F); /* he sinks 0.15 at most */
    floor_near = 5.0F;
    RUN(chaos0_spin);
    CHECK_NEAR(boss_body.pos.y, 1.0F, 1e-5F);
    floor_near = 1.05F;
    RUN(chaos0_spin);
    CHECK_NEAR(boss_body.pos.y, 1.05F, 1e-5F);
    for (i = 3; i < 119; i++) {
        RUN(chaos0_spin);
    }
    CHECK_INT(boss_body.submode, 3);
    RUN(chaos0_spin);
    CHECK_INT(boss_body.submode, 4);
    CHECK_INT(faced, 120);
    for (i = 0; i < 50; i++) {
        RUN(chaos0_spin);
    }
    CHECK_INT(boss_body.submode, 4);
    CHECK_FLOAT(chaos.motion.pace, 0.0F);
    RUN(chaos0_spin);
    CHECK_INT(boss_body.submode, MODE_DONE);
    CHECK_INT(chaos0_body_object.ang[1], 0);
    CHECK_FLOAT(chaos0_other_arm.scl[0], 1.0F);
    CHECK_INT(chaos.motion.wanted, ACTION_STAND);
    CHECK_INT(chaos.motion.state, MOTION_CHANGE);
    CHECK(!(motion_flags & MOTION_HOLDING));
}

/* ---- the jump and the pole ----------------------------------------------- */

static void jump_begin(int jump)
{
    int i;

    begin(BOSS_JUMP);
    for (i = 0; i < POLES; i++) {
        chaos0_poles[i].x = 1000.0F + (Float)i;
        chaos0_poles[i].y = 0.0F;
        chaos0_poles[i].z = 1000.0F;
    }
    CHAOS0_VARS(&boss_body)->jump = jump;
    chaos.flags = CHAOS0_CAN_ATTACK;
}

/* step him until submode, and give the steps it took */
static int jump_until(int submode)
{
    int steps = 0;

    do {
        RUN(chaos0_jump);
        CHECK(++steps < 1000);
    } while (boss_body.submode != submode);
    return steps;
}

TEST(he_jumps_halfway_to_player_0)
{
    jump_begin(JUMP_AT_PLAYER);
    hero.pos.z = 40.0F;
    RUN(chaos0_jump);
    CHECK_INT(row_set, SHAPES_FORMED);
    CHECK_LOG("sound 151;");
    CHECK_FLOAT(chaos.target.x, 50.0F);
    CHECK_FLOAT(chaos.target.z, 20.0F);
    CHECK_FLOAT(chaos.target.y, 0.0F);
    CHECK(!(chaos.flags & CHAOS0_CAN_ATTACK));
    CHECK_INT(chaos.motion.wanted, ACTION_LEAP);
    /* up 10 and back takes 2 * sqrt(2 * 10 / g) steps */
    CHECK_INT(CHAOS0_VARS(&boss_body)->count.flight[1], 54);
    CHECK_INT(jump_until(2), 28); /* past the peak */
    CHECK_INT(chaos.motion.wanted, ACTION_FALL);
    CHECK_LOG("");
    jump_until(3);
    CHECK_INT(chaos.motion.wanted, ACTION_LAND);
    CHECK_FLOAT(boss_body.pos.y, 0.0F);
    CHECK_NEAR(boss_body.pos.x, 51.0F, 1.0F);
    CHECK_LOG("splash 48 1 0;");
    RUN(chaos0_jump); /* he waits for the landing to end */
    CHECK_INT(boss_next_mode, BOSS_JUMP);
    motion_flags |= MOTION_ENDED;
    RUN(chaos0_jump);
    MODES(BOSS_WALK, BOSS_JUMP);
    CHECK(chaos.flags & CHAOS0_CAN_ATTACK);
}

TEST(he_jumps_onto_the_pole_nearest_player_0)
{
    jump_begin(JUMP_POLE);
    chaos0_poles[5].x = 90.0F;
    chaos0_poles[5].y = 65.0F;
    chaos0_poles[5].z = 30.0F;
    RUN(chaos0_jump);
    CHECK_FLOAT(chaos.target.x, 90.0F);
    CHECK_FLOAT(chaos.target.y, 130.0F);
    CHECK_FLOAT(chaos.target.z, 30.0F);
    jump_until(3);
    CHECK_FLOAT(boss_body.pos.x, 90.0F);
    CHECK_FLOAT(boss_body.pos.y, 130.0F);
    CHECK_INT(CHAOS0_VARS(&boss_body)->count.flight[0],
              CHAOS0_VARS(&boss_body)->count.flight[1]);
    CHECK_INT(chaos.motion.wanted, ACTION_LAND_POLE);
    RUN(chaos0_jump);
    MODES(BOSS_ON_POLE, BOSS_JUMP);
    CHECK_INT(boss_last_mode, BOSS_JUMP);
}

TEST(a_pole_sharing_his_x_or_z_sends_him_at_player_0)
{
    jump_begin(JUMP_POLE_AGAIN);
    chaos0_poles[2].x = 90.0F; /* its z is his */
    chaos0_poles[2].z = 0.0F;
    hero.pos.y = 8.0F;
    RUN(chaos0_jump);
    CHECK_INT(CHAOS0_VARS(&boss_body)->jump, JUMP_AT_PLAYER);
    CHECK_FLOAT(chaos.target.x, 50.0F);
    CHECK_FLOAT(chaos.target.y, 8.0F);
}

TEST(he_jumps_across_the_center)
{
    jump_begin(JUMP_ACROSS);
    form.center.x = 10.0F;
    floor_near = -3.0F;
    RUN(chaos0_jump);
    CHECK_NEAR(chaos.target.x, -50.0F, 1e-3F);
    CHECK_NEAR(chaos.target.z, 0.0F, 1e-2F);
    CHECK_FLOAT(chaos.target.y, 0.0F);
}

TEST(a_nan_place_takes_the_first_pole)
{
    NJS_POINT3 nowhere = {__builtin_nanf(""), 0.0F, 0.0F};

    CHECK_PTR(pole_nearest(&nowhere), &chaos0_poles[0]);
}

static void pole_step(int jump, Float distance)
{
    begin(BOSS_ON_POLE);
    CHAOS0_VARS(&boss_body)->jump = jump;
    hero.pos.x = distance;
    RUN(chaos0_on_pole);
    CHECK_INT(chaos.motion.wanted, ACTION_ON_POLE);
}

TEST(on_a_pole_he_has_5_punches)
{
    int i;

    pole_step(JUMP_POLE, 79.9F);
    MODES(BOSS_PUNCH, BOSS_ON_POLE);
    CHECK_INT(boss_repeats, 1);
    CHECK_INT(CHAOS0_VARS(&boss_body)->jump, JUMP_POLE_AGAIN);
    for (i = 1; i < 5; i++) {
        pole_step(JUMP_POLE_AGAIN, 79.9F);
        CHECK_INT(boss_next_mode, BOSS_PUNCH);
    }
    pole_step(JUMP_POLE_AGAIN, 79.9F);
    MODES(BOSS_JUMP, BOSS_ON_POLE);
    CHECK_INT(CHAOS0_VARS(&boss_body)->jump, JUMP_AT_PLAYER);
    pole_step(JUMP_POLE, 80.0F); /* out of reach, he takes another pole */
    MODES(BOSS_JUMP, BOSS_ON_POLE);
    CHECK_INT(CHAOS0_VARS(&boss_body)->jump, JUMP_POLE_AGAIN);
    CHECK_INT(pole_punches, 5);
}

/* ---- the hit, the melt and the puddle ------------------------------------ */

static void hit(void)
{
    chaos0_hit(&boss, &boss_motion, &chaos);
}

static void hit_until_done(Float health)
{
    int i;

    begin(BOSS_HIT);
    chaos.health = health;
    chaos.figures = FIGURE_BODY;
    hit();
    CHECK_INT(row_set, SHAPES_NONE);
    CHECK_INT(brain_shown, 0);
    CHECK_FLOAT(chaos.health, health - 1.0F);
    CHECK_INT(deform.mode, DEFORM_MELT);
    CHECK_LOG("sound 153;");
    hit();
    CHECK_INT(boss_body.submode, 1);
    chaos.motion.current = ACTION_HIT;
    hit();
    CHECK_INT(boss_body.submode, 2);
    CHECK_INT((Uint16)chaos.figures,
              FIGURE_MELTING | FIGURE_PUDDLE | FIGURE_BODY);
    for (i = 0; i < 89; i++) {
        chaos.steps = 7;
        hit();
        /* the pace is the root of the share: past half after a quarter */
        CHECK_INT(blinked, chaos.motion.pace > 0.5F ? 0 : 7);
    }
    CHECK_INT(boss_body.submode, 2);
    hit();
    if (boss_body.submode == 2) {
        hit(); /* the last may round a step over */
    }
}

TEST(a_hit_melts_him_into_the_puddle)
{
    hit_until_done(3.0F);
    CHECK_LOG("splash 64 1.5 0;sound 154;");
    CHECK_INT(boss_body.submode, MODE_DONE);
    MODES(BOSS_FLOW_ACROSS, BOSS_HIT);
    CHECK_INT(chaos.figures, FIGURE_PUDDLE);
    CHECK_INT(deforms, 1);
    CHECK_NEAR(chaos.scale.x, 1.4F, 0.01F);
    CHECK_NEAR(deform.scale, 1.0F, 0.01F);
    hit_until_done(2.0F);
    MODES(BOSS_FLOW_AFTER, BOSS_HIT);
}

TEST(his_last_hit_clears_the_stage)
{
    fight_camera = 1;
    hit_until_done(1.0F);
    CHECK_LOG("splash 64 1.5 0;splash 15 3.5 1;splash 15 2.5 2;"
              "splash 15 0.5 2.5;blobs 8;puddle 1;sound 154;clear;kill;");
    CHECK_INT(boss_body.submode, 3);
    CHECK_INT(fight_camera, 0);
    CHECK_INT(boss_next_mode, BOSS_HIT);
    CHECK_INT(deforms, 0);
    hit(); /* and there he stays */
    CHECK_LOG("");
}

static int melt_until_done(void (*mode)(struct task_work *work,
                                        struct task_motion *motion,
                                        struct chaos *extra))
{
    int steps = 0;

    boss_return_mode = BOSS_SPIN;
    RUN(mode);
    CHECK_INT(row_set, SHAPES_MELTING);
    chaos.motion.current = ACTION_WALK;
    RUN(mode);
    CHECK_INT(boss_body.submode, 1); /* until he stands */
    chaos.motion.current = ACTION_STAND;
    RUN(mode);
    CHECK_INT(boss_body.submode, 2);
    CHECK_FLOAT(chaos.scale.y, 0.0F);
    do {
        RUN(mode);
        CHECK(++steps < 200);
        if (steps == 45) { /* a quarter of the way is half melted */
            CHECK_NEAR(chaos.motion.pace, 0.5F, 1e-3F);
            CHECK_NEAR(boss_shapes[SHAPE_LOWER].center.y, 3.75F, 0.01F);
            CHECK_NEAR(chaos.scale.x, 2.5F * 1.4F / 3.0F, 1e-3F);
            CHECK_NEAR(chaos.scale.y, 0.7F, 1e-3F);
        }
    } while (boss_body.submode != MODE_DONE);
    MODES(BOSS_SPIN, boss_body.mode);
    CHECK_INT(deforms, 1);
    CHECK_INT(whirls, steps + 2); /* the sound, each step but the last */
    return steps;
}

TEST(he_melts_in_180_steps)
{
    begin(BOSS_MELT);
    CHECK_NEAR(melt_until_done(chaos0_melt), 180, 1);
    CHECK_INT(chaos.figures, FIGURE_PUDDLE);
    CHECK_NEAR(chaos.motion.pace, 1.0F, 0.01F);
    CHECK_INT(brain_shown, 0);
}

TEST(he_forms_in_180_steps)
{
    begin(BOSS_FORM);
    brain_shown = 0;
    CHECK_NEAR(melt_until_done(chaos0_form), 180, 1);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    CHECK_NEAR(chaos.motion.pace, 0.0F, 0.01F);
    CHECK_INT(brain_shown, 1);
}

TEST(the_puddle_flows_across_and_forms)
{
    begin(BOSS_FLOW_ACROSS);
    RUN(chaos0_flow_across);
    CHECK_INT(row_set, SHAPES_FLAT);
    CHECK_NEAR(chaos.target.x, -60.0F, 1e-3F);
    CHECK_INT(boss_body.ang.y & 0xffff, 0x8000);
    CHECK_INT(steered, 1);
    boss_body.pos.x = -49.3F;
    RUN(chaos0_flow_across);
    CHECK_INT(boss_next_mode, BOSS_FLOW_ACROSS);
    boss_body.pos.x = -49.5F;
    RUN(chaos0_flow_across);
    MODES(BOSS_FORM, BOSS_SPIN);
}

TEST(the_puddle_flows_to_where_player_0_was)
{
    int i;

    begin(BOSS_FLOW_AFTER);
    RUN(chaos0_flow_after);
    hero.pos.x = 0.0F; /* he has moved on, and it doesn't follow */
    RUN(chaos0_flow_after);
    CHECK_FLOAT(chaos.target.x, 100.0F);
    CHECK_INT(boss_next_mode, BOSS_FLOW_AFTER);
    boss_body.pos.x = 97.7F;
    RUN(chaos0_flow_after);
    MODES(BOSS_FORM, BOSS_JUMP);
    CHECK_INT(CHAOS0_VARS(&boss_body)->jump, JUMP_POLE);
    begin(BOSS_FLOW_AFTER); /* never there, he gives up on the 241st */
    for (i = 0; i < 240; i++) {
        RUN(chaos0_flow_after);
    }
    CHECK_INT(boss_next_mode, BOSS_FLOW_AFTER);
    RUN(chaos0_flow_after);
    CHECK_INT(boss_next_mode, BOSS_FORM);
}

/* ---- the barrier and the fall -------------------------------------------- */

static void barrier(void)
{
    chaos0_barrier(&boss_body, &chaos);
}

static void barrier_up(void)
{
    begin(BOSS_BARRIER);
    barrier();
    CHECK_INT(row_set, SHAPES_BARRIER);
    CHECK_INT(boss_body.submode, 1);
    chaos.motion.current = ACTION_BARRIER_UP;
    barrier();
    CHECK_INT(boss_body.submode, 2);
    CHECK(chaos.flags & CHAOS0_BARRIER);
}

TEST(his_barrier_falls_untouched)
{
    barrier_up();
    barrier();
    CHECK_INT(boss_body.submode, 3);
    barrier();
    CHECK_INT(boss_body.submode, MODE_DONE);
    CHECK_INT(row_set, SHAPES_FORMED);
    CHECK(!(chaos.flags & CHAOS0_BARRIER));
    CHECK_INT(chaos.motion.wanted, ACTION_BARRIER_DOWN);
    MODES(BOSS_WALK, BOSS_BARRIER);
}

TEST(his_barrier_throws_who_touches_it)
{
    int i;

    barrier_up();
    boss_body.flags = COLLISION_TOUCHING;
    barrier();
    CHECK(threw);
    CHECK_FLOAT(thrown.x, -1.2F);
    CHECK_FLOAT(thrown.y, 1.2F);
    boss_body.flags = 0;
    for (i = 0; i < 9; i++) {
        barrier();
    }
    CHECK_INT(boss_body.submode, 2);
    barrier();
    CHECK_INT(boss_body.submode, 3);
    for (i = 0; i < 3; i++) { /* from 0.5, by 0.125 */
        barrier();
    }
    CHECK_INT(boss_body.submode, 3);
    barrier();
    CHECK_INT(boss_body.submode, MODE_DONE);
}

TEST(his_barrier_stays_for_a_ball_near_him)
{
    barrier_up();
    hero.flags = PLAYER_BALL;
    hero.pos.x = 50.0F;
    barrier();
    CHECK_INT(boss_body.submode, 2);
    hero.pos.x = 50.1F;
    barrier();
    CHECK_INT(boss_body.submode, 3);
}

TEST(thrown_he_falls_and_takes_his_hit)
{
    int i;

    begin(BOSS_FALL);
    chaos.steps = 5;
    boss_body.pos.y = 5.0F;
    RUN(chaos0_fall);
    CHECK_INT(chaos.motion.wanted, ACTION_THROWN);
    CHECK_INT(blinked, 5);
    CHECK_NEAR(boss_body.pos.x, -2.0F, 1e-3F); /* away from player 0 */
    CHECK_NEAR(boss_body.pos.y, 5.0F - 0.027222222F, 1e-5F);
    for (i = 1; i < 9; i++) {
        RUN(chaos0_fall);
    }
    CHECK_NEAR(boss_body.pos.x, -18.0F, 1e-2F);
    CHECK_INT(boss_body.submode, 1);
    for (; boss_body.submode != MODE_DONE; i++) {
        CHECK(i < 100);
        RUN(chaos0_fall);
    }
    CHECK_INT(i, 19); /* n(n + 1) / 2 * g passes 5 */
    CHECK_NEAR(boss_body.pos.x, -18.0F, 1e-2F);
    CHECK_FLOAT(boss_body.pos.y, 0.0F);
    CHECK_INT(blinked, 0);
    MODES(BOSS_HIT, BOSS_FALL);
}

TEST(he_falls_past_a_floor_over_60)
{
    begin(BOSS_FALL);
    boss_body.pos.y = 62.0F;
    floor_near = floor_far = 70.0F;
    RUN(chaos0_fall);
    CHECK(boss_body.submode != MODE_DONE);
    boss_body.pos.y = 60.0F;
    RUN(chaos0_fall);
    CHECK_INT(boss_body.submode, MODE_DONE);
    CHECK_FLOAT(boss_body.pos.y, 70.0F);
}

/* ---- the land ------------------------------------------------------------ */

TEST(the_low_land_shows_and_hides)
{
    static struct land_entry entries[3];

    entries[0].flags = LAND_LOW;
    entries[1].flags = LAND_DRAWN;
    entries[2].flags = LAND_LOW | LAND_DRAWN;
    chaos0_land.entries = entries;
    chaos0_land.count = 3;
    land_show_low(1);
    CHECK(entries[0].flags & LAND_DRAWN);
    CHECK(entries[1].flags & LAND_DRAWN);
    CHECK(entries[2].flags & LAND_DRAWN);
    land_show_low(0);
    CHECK(!(entries[0].flags & LAND_DRAWN));
    CHECK(entries[1].flags & LAND_DRAWN);
    CHECK(!(entries[2].flags & LAND_DRAWN));
    CHECK(entries[2].flags & LAND_LOW);
}
