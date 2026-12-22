/* modules/b_chaos2/boss.c: Chaos 2's modes, each run alone, how he chooses
 * his attacks, and his hits */
#include "check.h"

#include "b_chaos2/boss.c"

#include "modules/b_chaos0/fight.h"

/* the disc's data that his modes write */
static NJS_OBJECT arm;
static NJS_MODEL puddle_model;
NJS_OBJECT *chaos2_stretch_hides[] = {&arm, NULL};
NJS_OBJECT *chaos2_arm_nodes[] = {&arm, NULL};
NJS_OBJECT chaos_puddle = {.model = &puddle_model};

/* what rand gives in turn, as shares of its range. the last goes on */
static Float rolls[4];
static int roll;

int rand(void)
{
    Float share = rolls[roll];

    if (roll < 3) {
        roll++;
    }
    return (int)(share * ((Float)RAND_MAX + 1.0F));
}

static struct deform deform;
static int deforms, trails, activity;
static struct task children[4];
static struct task_work child_works[4];
static int made;
static Bool no_tasks;

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 difference = (Sint16)(to - from);

    if (difference <= step && difference >= -step) {
        return (Uint16)to;
    }
    return (Uint16)(difference < 0 ? from - step : from + step);
}

Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

int knuckles_get_activity(int player)
{
    CHECK_INT(player, 0);
    return activity;
}

void vibration_start(int pad, int power, int freq, int time)
{
    say("shake %d %d %d %d;", pad, power, freq, time);
}

void vibration_start_fading(int pad, int power, int freq, int length)
{
    say("fade %d %d %d %d;", pad, power, freq, length);
}

void deform_step(struct deform *given)
{
    CHECK_PTR(given, &deform);
    CHECK_INT(given->mode, DEFORM_RESTORE);
    deforms++;
}

void chaos_effect_trail(NJS_POINT3 *from, NJS_POINT3 *to, int count)
{
    CHECK_INT(count, 2);
    CHECK_PTR(to, &((struct boss_point *)from)->last);
    trails++;
}

struct task *chaos_emerald_create(NJS_POINT3 *home, int slot)
{
    CHECK_PTR(home, &boss_points[10 + slot].pos);
    say("emerald %d;", slot);
    return NULL;
}

void chaos_emerald_return_all(void)
{
    say("emeralds back;");
}

void blob_place(struct task_work *work, int unused, int count)
{
    (void)unused;
    CHECK_PTR(work, &boss_body);
    say("blobs %d;", count);
}

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task;

    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 2);
    if (no_tasks) {
        return NULL;
    }
    CHECK(made < 4);
    task = &children[made];
    memset(task, 0, sizeof *task);
    memset(&child_works[made], 0, sizeof child_works[made]);
    task->work = &child_works[made++];
    task->step = step;
    return task;
}

struct task *chaos_create_child(Uint16 flags, void (*step)(struct task *task),
                                struct task *parent, NJS_POINT3 *offset)
{
    CHECK_INT(flags, TASK_MOTION | TASK_WORK);
    CHECK_PTR(step, chaos2_blight_step);
    CHECK_PTR(parent, &boss);
    CHECK(offset == NULL);
    made = 0;
    say("blight;");
    return task_create(TASK_WORK, 2, step);
}

#define RUN(function) function(&boss_body, &boss_motion, &chaos)
#define MODES(next, last)                                                      \
    do {                                                                       \
        CHECK_INT(boss_next_mode, next);                                       \
        CHECK_INT(boss_last_mode, last);                                       \
    } while (0)

static void begin(int mode)
{
    fight_begin();
    memset(&deform, 0, sizeof deform);
    memset(boss_points, 0, sizeof boss_points);
    body_deform = &deform;
    boss_body.mode = boss_next_mode = mode;
    form.full_scale = 1.4F;
    form.stretch_speed = 1.0F;
    form.turn = 0x200;
    form.attack_wait = 100;
    form.attack_wait_random = 50;
    chaos.health = 4.0F;
    deforms = trails = activity = made = roll = 0;
    no_tasks = FALSE;
    memset(rolls, 0, sizeof rolls);
    brain_shown = 0;
    boss_waiting = 0;
}

/* the shapes on, a digit each */
static const char *shapes_on(void)
{
    static char on[BOSS_SHAPES + 1];
    int i;

    for (i = 0; i < BOSS_SHAPES; i++) {
        on[i] = boss_shapes[i].flags & SHAPE_OFF ? '0' : '1';
    }
    return on;
}

TEST(each_row_turns_its_shapes_on)
{
    begin(BOSS_CHASE);
    chaos2_set_shapes(&boss_body, SHAPES_NONE);
    CHECK_STR(shapes_on(), "00000000000000");
    chaos2_set_shapes(&boss_body, SHAPES_BODY);
    CHECK_STR(shapes_on(), "11111111111000");
    chaos2_set_shapes(&boss_body, SHAPES_PUDDLE);
    CHECK_STR(shapes_on(), "00000000000010");
    chaos2_set_shapes(&boss_body, SHAPES_CORE);
    CHECK_STR(shapes_on(), "00000000000001");
    CHECK(!(boss_shapes[0].levels & SHAPE_GUARD));
    chaos2_set_shapes(&boss_body, SHAPES_MELTED);
    CHECK_STR(shapes_on(), "00000000000011");
    CHECK(boss_shapes[0].levels & SHAPE_GUARD); /* only while melted */
    chaos2_set_shapes(&boss_body, SHAPES_BARRIER);
    CHECK_STR(shapes_on(), "00000000000100");
    CHECK(!(boss_shapes[0].levels & SHAPE_GUARD));
}

TEST(his_shapes_follow_his_points)
{
    static const int of[] = {0, 1, 1, 3, 5, 7, 11, 2, 4, 6, 10};
    int i;

    begin(BOSS_CHASE);
    for (i = 0; i < 12; i++) {
        boss_points[i].pos.x = (Float)i;
        boss_points[i].pos.y = 100.0F;
    }
    chaos2_place_shapes(&boss_body);
    for (i = 0; i < 11; i++) {
        CHECK_FLOAT(boss_shapes[i].center.x, (Float)of[i]);
        CHECK_FLOAT(boss_shapes[i].center.y, i == 1   ? 105.0F
                                             : i == 2 ? 95.0F
                                                      : 100.0F);
    }
}

/* ---- the chase ----------------------------------------------------------- */

TEST(he_chases_player_0)
{
    int i;

    begin(BOSS_CHASE);
    chaos.steps = 1;
    chaos.flags = CHAOS2_BUSY;
    RUN(chaos2_chase);
    CHECK_INT(boss_body.submode, 1);
    CHECK_INT(chaos.motion.wanted, ACTION_WALK);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    CHECK_INT(brain_shown, 1);
    CHECK(!(chaos.flags & CHAOS2_BUSY));
    CHECK_STR(shapes_on(), "11111111111000");
    chaos.motion.current = ACTION_WALK;
    RUN(chaos2_chase);
    CHECK_INT(steered, 0);
    for (i = 0; i < 30; i++) {
        RUN(chaos2_chase);
    }
    CHECK_FLOAT(chaos.target.x, 100.0F);
    CHECK_INT(steered, 30);
    CHECK_LOG("");
    RUN(chaos2_chase);
    CHECK_LOG("sound 2cd;");
    chaos.steps = 0x100;
    RUN(chaos2_chase);
    CHECK_LOG("splash 8 0.5 1;");
}

TEST(his_chase_leaves_spots_every_5)
{
    begin(BOSS_CHASE);
    boss_body.submode = 2;
    chaos_travel = 5.0F;
    RUN(chaos2_chase);
    CHECK_INT(made, 0);
    chaos_travel = 12.5F; /* one spot, however far */
    RUN(chaos2_chase);
    CHECK_INT(made, 1);
    CHECK_PTR(children[0].step, chaos_spot_step);
    CHECK_FLOAT(child_works[0].vars.f[0], 1.6F);
    CHECK_FLOAT(chaos_travel, 2.5F);
    no_tasks = TRUE; /* no room for one, so the way is kept */
    chaos_travel = 7.0F;
    RUN(chaos2_chase);
    CHECK_FLOAT(chaos_travel, 7.0F);
}

/* ---- the barrier --------------------------------------------------------- */

static void barrier(void)
{
    chaos2_barrier(&boss_body, &chaos);
}

static void barrier_up(void)
{
    begin(BOSS_BARRIER);
    barrier();
    CHECK_INT(boss_body.submode, 1);
    CHECK_STR(shapes_on(), "00000000000100");
    CHECK_INT(chaos.motion.wanted, ACTION_BARRIER_UP);
    CHECK(chaos.flags & CHAOS2_BARRIER);
    chaos.motion.current = ACTION_BARRIER_UP;
    barrier();
    CHECK_INT(boss_body.submode, 2);
}

TEST(his_barrier_falls_when_no_ball_comes)
{
    barrier_up();
    barrier();
    CHECK_INT(boss_body.submode, 3);
    CHECK_INT(chaos.motion.wanted, ACTION_BARRIER_DOWN);
    CHECK_FLOAT(chaos.barrier_glow, 0.0625F);
    barrier(); /* dark, but his arms aren't down */
    CHECK_FLOAT(chaos.barrier_glow, 0.0F);
    CHECK_INT(boss_body.submode, 3);
    motion_flags |= MOTION_HOLDING;
    barrier();
    CHECK_INT(boss_body.submode, MODE_DONE);
    MODES(BOSS_CHASE, BOSS_BARRIER);
    CHECK_STR(shapes_on(), "11111111111000");
    CHECK(!(chaos.flags & CHAOS2_BARRIER));
    CHECK(!(motion_flags & MOTION_HOLDING));
}

TEST(his_barrier_throws_and_stays_11_steps)
{
    int i;

    barrier_up();
    boss_body.flags = COLLISION_TOUCHING;
    barrier();
    CHECK(threw);
    CHECK_FLOAT(thrown.x, -1.2F);
    CHECK_FLOAT(thrown.y, 1.2F);
    CHECK_LOG("sound 152;shake 0 7 30 2;");
    boss_body.flags = 0;
    for (i = 0; i < 9; i++) {
        barrier();
    }
    CHECK_INT(boss_body.submode, 2);
    CHECK_FLOAT(chaos.barrier_glow, 0.5F); /* its most */
    barrier();
    CHECK_INT(boss_body.submode, 3);
}

TEST(his_barrier_stays_for_a_ball_within_70)
{
    barrier_up();
    hero.flags = PLAYER_BALL;
    hero.pos.x = 70.0F;
    barrier();
    CHECK_INT(boss_body.submode, 2);
    hero.pos.x = 70.1F;
    barrier();
    CHECK_INT(boss_body.submode, 3);
}

static Bool ask(void)
{
    boss_next_mode = BOSS_CHASE;
    return chaos2_ask_barrier(&boss_body, &chaos);
}

TEST(he_raises_it_to_a_ball_or_a_punch_in_front)
{
    begin(BOSS_CHASE);
    hero.pos.x = 70.0F;
    CHECK(!ask()); /* he only stands there */
    hero.flags = PLAYER_BALL;
    CHECK(ask());
    MODES(BOSS_BARRIER, BOSS_CHASE);
    hero.flags = 0;
    activity = KNUCKLES_PUNCHING;
    CHECK(ask());
    hero.pos.x = 70.1F;
    CHECK(!ask());
    CHECK_INT(boss_next_mode, BOSS_CHASE);
    hero.pos.x = 40.0F;
    boss_body.ang.y = 0x2000; /* 45 degrees off, either way */
    CHECK(ask());
    boss_body.ang.y = 0x2001;
    CHECK(!ask());
    boss_body.ang.y = 0xe000;
    CHECK(ask());
    boss_body.ang.y = 0xdfff;
    CHECK(!ask());
    boss_body.ang.y = 0;
    chaos.flags = CHAOS2_BUSY;
    CHECK(!ask());
    chaos.flags = CHAOS2_BARRIER;
    CHECK(!ask());
}

/* ---- his choice ---------------------------------------------------------- */

/* the attack at health for what rand gives: first the wait's share, then
 * the choice's, then the punches' */
static void choose(Float health, Float choice, Float punches)
{
    begin(BOSS_CHASE);
    chaos.health = health;
    chaos.attack_timer = 1;
    boss_repeats = 9;
    rolls[0] = 0.5F;
    rolls[1] = choice;
    rolls[2] = punches;
    RUN(chaos2_choose_attack);
    CHECK_INT(chaos.attack_timer, 125);
}

#define CHOSE(next, back, repeats)                                             \
    do {                                                                       \
        MODES(next, BOSS_CHASE);                                               \
        CHECK_INT(boss_return_mode, back);                                     \
        CHECK_INT(boss_repeats, repeats);                                      \
    } while (0)

TEST(he_waits_his_time_out_before_an_attack)
{
    begin(BOSS_CHASE);
    chaos.attack_timer = 3;
    RUN(chaos2_choose_attack);
    RUN(chaos2_choose_attack);
    CHECK_INT(boss_next_mode, BOSS_CHASE);
    CHECK_INT(chaos.attack_timer, 1);
    boss_next_mode = BOSS_HIT; /* another mode is due: the wait stops */
    RUN(chaos2_choose_attack);
    CHECK_INT(chaos.attack_timer, 1);
    boss_next_mode = BOSS_CHASE;
    RUN(chaos2_choose_attack);
    CHECK_INT(boss_next_mode, BOSS_STRETCH);
    boss_next_mode = BOSS_CHASE;
    boss_body.mode = BOSS_LEAP;
    chaos.attack_timer = 1;
    RUN(chaos2_choose_attack);
    CHECK_INT(chaos.attack_timer, 1);
}

TEST(at_4_he_stretches_or_bounces)
{
    choose(4.0F, 0.75F, 0.25F);
    CHOSE(BOSS_STRETCH, BOSS_CHASE, 2);
    choose(4.0F, 0.0F, 0.5F);
    CHOSE(BOSS_STRETCH, BOSS_CHASE, 3);
    choose(4.0F, 0.76F, 0.0F);
    CHOSE(BOSS_TO_BALL, BOSS_BOUNCE, 9);
}

TEST(at_3_he_stretches_or_spreads_then_leaps)
{
    choose(3.0F, 0.59F, 0.25F);
    CHOSE(BOSS_STRETCH, BOSS_LEAP, 2);
    choose(3.0F, 0.61F, 0.0F);
    CHOSE(BOSS_SPREAD, BOSS_LEAP, 9);
}

TEST(at_2_and_1_he_bursts_too)
{
    Float health;

    for (health = 1.0F; health < 3.0F; health += 1.0F) {
        choose(health, 0.59F, 0.9F);
        CHOSE(BOSS_STRETCH, BOSS_CHASE, 3);
        choose(health, 0.7F, 0.0F);
        CHOSE(BOSS_TO_BALL, BOSS_BURST, 9);
        choose(health, 0.81F, 0.0F);
        CHOSE(BOSS_SPREAD, BOSS_CHASE, 9);
    }
    choose(0.0F, 0.9F, 0.0F);
    CHECK_INT(boss_next_mode, BOSS_CHASE);
}

/* ---- the stretched arm --------------------------------------------------- */

static void stretch(void)
{
    chaos2_stretch(&boss_body, &chaos, &chaos.motion);
}

static int stretch_until(int submode)
{
    int steps = 0;

    do {
        stretch();
        CHECK(++steps < 500);
    } while (boss_body.submode != submode);
    return steps;
}

static void stretch_out(int repeats)
{
    begin(BOSS_STRETCH);
    boss_return_mode = BOSS_CHASE;
    boss_repeats = repeats;
    stretch();
    CHECK_INT(boss_body.submode, 2);
    CHECK_INT(boss_repeats, repeats - 1);
    CHECK_INT(chaos.motion.wanted, ACTION_WIND_UP);
    CHECK_INT(boss_shapes[SHAPE_FIST_10].levels & SHAPE_ATTACK, 3);
    CHECK_LOG("sound 14d;flash;");
    motion_flags |= MOTION_ENDED;
    stretch(); /* the wind-up's end isn't it */
    CHECK_INT(boss_body.submode, 2);
    CHECK_LOG("flash;");
    chaos.motion.current = ACTION_STRETCHED;
    stretch();
    CHECK_INT(boss_body.submode, 4);
    CHECK_LOG("flash;splash 10 0.5 2;sound 14e;");
    CHECK(chaos.figures & FIGURE_STRETCH);
    CHECK(motion_flags & MOTION_HOLDING);
    CHECK(arm.evalflags & NJD_EVAL_HIDE);
}

TEST(his_arm_reaches_player_0_and_comes_back)
{
    stretch_out(1);
    CHECK_INT(stretch_until(5), 8);
    CHECK_LOG("sound 15f;");
    CHECK_NEAR(chaos2_arm_node.scl[0], 1.0F + (10.0F / 3.0F), 1e-4F);
    CHECK_FLOAT(chaos.motion.pace, 0.0F);
    stretch();
    CHECK_FLOAT(chaos.reach, 100.0F);
    CHECK_NEAR(chaos.motion.pace, 0.01F, 1e-6F);
    CHECK_NEAR(chaos2_stretch_arm.scl[0], 1.125F, 1e-4F);
    CHECK_NEAR(chaos2_stretch_hand.scl[0], 1.0F / 1.125F, 1e-4F);
    chaos.motion.pace = 0.59F;
    hero.pos.x = 80.0F; /* he aims until 0.6 */
    stretch();
    CHECK_FLOAT(chaos.reach, 80.0F);
    hero.pos.x = 200.0F;
    stretch();
    CHECK_FLOAT(chaos.reach, 80.0F);
    CHECK_FLOAT(chaos2_stretch_hand.scl[0], 0.2F); /* its least */
    stretch_until(6);
    CHECK_FLOAT(chaos.motion.pace, 1.0F);
    CHECK_INT(boss_shapes[SHAPE_FIST_10].levels & SHAPE_ATTACK, 1);
    CHECK_NEAR(stretch_until(7), 15, 1);
    CHECK_FLOAT(chaos.motion.pace, 1.0F);
    CHECK_INT(aim_yaw, 0);
    CHECK_NEAR(stretch_until(8), 15, 1);
    CHECK(!(chaos.figures & FIGURE_STRETCH));
    CHECK(!(arm.evalflags & NJD_EVAL_HIDE));
    CHECK_INT(chaos.motion.wanted, ACTION_STRETCHED);
    CHECK_INT(stretch_until(9), 181);
    CHECK_INT(boss_next_mode, BOSS_STRETCH);
    stretch();
    CHECK_INT(boss_body.submode, 9);
    motion_flags |= MOTION_ENDED;
    stretch();
    CHECK_INT(boss_body.submode, MODE_DONE);
    MODES(BOSS_CHASE, BOSS_STRETCH);
    CHECK_FLOAT(chaos2_arm_node.scl[0], 1.0F);
    CHECK_FLOAT(chaos2_stretch_arm.scl[0], 1.0F);
    CHECK_FLOAT(chaos2_stretch_hand.scl[0], 1.0F);
    CHECK(chaos2_arm_node.evalflags & NJD_EVAL_UNIT_SCL);
}

TEST(with_player_0_near_he_only_swells_it)
{
    stretch_out(2);
    hero.pos.x = 50.0F;
    CHECK_INT(stretch_until(7), 8);
    CHECK_LOG("");
    CHECK_INT(boss_shapes[SHAPE_FIST_10].levels & SHAPE_ATTACK, 1);
    stretch_until(9);
    motion_flags |= MOTION_ENDED;
    stretch();
    CHECK_INT(boss_body.submode, 1); /* once more, if he isn't nearer */
    hero.pos.x = 49.9F;
    stretch();
    MODES(BOSS_PUNCH, BOSS_STRETCH);
}

TEST(his_arm_turns_2_degrees_a_step)
{
    begin(BOSS_STRETCH);
    aim_yaw = aim_pitch = 0;
    aim_target.x = 0.0F;
    aim_target.y = 95.0F; /* and 5 above */
    aim_target.z = 100.0F;
    stretch_aim(&boss_body, &chaos, &chaos.motion);
    CHECK_INT((Sint16)aim_yaw, -364);
    CHECK_INT((Sint16)aim_pitch, -364);
    aim_yaw = 0xc000 + 100;
    aim_pitch = 0xe000 - 100;
    stretch_aim(&boss_body, &chaos, &chaos.motion);
    CHECK_NEAR(aim_yaw & 0xffff, 0xc000, 1);
    CHECK_NEAR(aim_pitch & 0xffff, 0xe000, 1);
}

/* ---- the punch ----------------------------------------------------------- */

static void punch(void)
{
    chaos2_punch(&boss_body, &chaos, &chaos);
}

static void punch_begin(Float z, int repeats)
{
    begin(BOSS_PUNCH);
    boss_return_mode = BOSS_CHASE;
    boss_repeats = repeats;
    hero.pos.x = 30.0F;
    hero.pos.z = z;
    rolls[0] = 0.51F;
}

TEST(he_punches_with_the_hand_on_player_0s_side)
{
    int i;

    punch_begin(-10.0F, 1);
    punch();
    CHECK_INT(boss_body.submode, 2);
    CHECK_LOG("");
    punch();
    CHECK_INT(boss_body.submode, 3);
    CHECK_INT(chaos.motion.wanted, ACTION_PUNCH_6);
    CHECK_INT(boss_shapes[SHAPE_FIST_6].levels & SHAPE_ATTACK, 3);
    CHECK_INT(boss_shapes[SHAPE_FIST_10].levels & SHAPE_ATTACK, 0);
    CHECK_LOG("sound 14d;");
    chaos.motion.frame = 20.0F;
    punch();
    CHECK_LOG("");
    chaos.motion.frame = 20.5F;
    punch();
    punch();
    CHECK_LOG("sound 14e;"); /* heard once */
    CHECK_INT(trails, 3);
    motion_flags |= MOTION_ENDED;
    punch(); /* another action's end, which he drops */
    CHECK_INT(boss_body.submode, 3);
    CHECK(!(motion_flags & MOTION_ENDED));
    chaos.motion.current = ACTION_PUNCH_6;
    motion_flags |= MOTION_ENDED;
    punch();
    CHECK_INT(boss_body.submode, 6);
    CHECK(motion_flags & MOTION_HOLDING);
    for (i = 0; i < 180; i++) {
        punch();
    }
    CHECK_INT(boss_body.submode, 6);
    punch();
    CHECK_INT(boss_body.submode, 4);
    punch();
    CHECK_INT(boss_body.submode, MODE_DONE);
    MODES(BOSS_CHASE, BOSS_PUNCH);
    CHECK_INT(boss_shapes[SHAPE_FIST_6].levels & SHAPE_ATTACK, 1);
    CHECK_INT(boss_shapes[SHAPE_FIST_10].levels & SHAPE_ATTACK, 1);
    CHECK(!(chaos.flags & CHAOS2_BUSY));
    punch_begin(10.0F, 2);
    punch();
    punch();
    CHECK_INT(chaos.motion.wanted, ACTION_PUNCH_10);
    CHECK_INT(boss_shapes[SHAPE_FIST_10].levels & SHAPE_ATTACK, 3);
    boss_body.submode = 4;
    punch();
    CHECK_INT(boss_body.submode, 1); /* and once more */
}

TEST(half_his_punches_begin_with_a_feint)
{
    punch_begin(0.0F, 1);
    rolls[0] = 0.5F;
    punch();
    CHECK_INT(boss_body.submode, 5);
    CHECK_INT(chaos.motion.wanted, ACTION_FEINT);
    motion_flags |= MOTION_ENDED;
    punch();
    CHECK_INT(boss_body.submode, 5);
    chaos.motion.current = ACTION_FEINT;
    motion_flags |= MOTION_ENDED;
    punch();
    CHECK_INT(boss_body.submode, 2);
}

TEST(past_50_he_stretches_instead)
{
    punch_begin(0.0F, 1);
    hero.pos.x = 50.0F;
    punch();
    CHECK_INT(boss_next_mode, BOSS_PUNCH);
    boss_body.submode = 1;
    hero.pos.x = 50.1F;
    punch();
    MODES(BOSS_STRETCH, BOSS_PUNCH);
}

/* ---- hit, melt, form and gather ------------------------------------------ */

static void hit(void)
{
    chaos2_hit(&boss, &boss_motion, &chaos);
}

static void hit_until_done(Float health)
{
    int steps = 0;

    begin(BOSS_HIT);
    chaos.health = health;
    chaos.figures = FIGURE_BODY;
    brain_shown = 1;
    hit();
    CHECK_FLOAT(chaos.health, health - 1.0F);
    CHECK_INT(chaos.blink, 1);
    CHECK_INT(brain_shown, 0);
    CHECK_STR(shapes_on(), "00000000000000");
    CHECK_LOG("sound 153;");
    hit();
    CHECK_INT(boss_body.submode, 1);
    chaos.motion.current = ACTION_HIT;
    hit();
    CHECK_INT(boss_body.submode, 2);
    CHECK_INT(deform.mode, DEFORM_MELT);
    do {
        hit();
        CHECK(++steps < 100);
        if (steps == 15) { /* a quarter of the way is half melted */
            CHECK_NEAR(chaos.motion.pace, 0.5F, 1e-3F);
            CHECK_NEAR(chaos.scale.y, 0.75F * 1.4F, 1e-3F);
            CHECK_NEAR(boss_shapes[SHAPE_CORE].center.y, 0.0F, 0.02F);
        }
    } while (boss_body.submode != MODE_DONE);
    CHECK_NEAR(steps, 60, 1);
    CHECK_INT(deforms, 1);
    CHECK_INT(chaos.blink, 0);
    CHECK_INT(chaos.figures, FIGURE_PUDDLE);
    CHECK(chaos.flags & CHAOS2_STRUCK);
    CHECK_STR(shapes_on(), "00000000000010");
    CHECK_FLOAT(boss_shapes[SHAPE_PUDDLE].radius, 1.4F);
}

TEST(a_hit_melts_him_and_he_gathers)
{
    hit_until_done(2.0F);
    CHECK_LOG("emerald 0;emerald 1;splash 64 1.5 0;sound 154;");
    MODES(BOSS_GATHER, BOSS_HIT);
    CHECK_INT(boss_return_mode, BOSS_CHASE);
}

TEST(his_last_hit_clears_the_stage)
{
    hit_until_done(1.0F);
    CHECK_LOG("emerald 0;emerald 1;splash 64 1.5 0;splash 15 3.5 1;"
              "splash 15 2.5 2;splash 15 0.5 2.5;blobs 12;sound 154;clear;"
              "kill;");
    CHECK_INT(boss_next_mode, BOSS_HIT);
}

static void melt_until_done(void (*mode)(struct task_work *work,
                                         struct task_motion *motion,
                                         struct chaos *extra))
{
    int steps = 0;

    boss_return_mode = BOSS_LEAP;
    hero.pos.x = 0.0F;
    hero.pos.z = 50.0F;
    RUN(mode);
    CHECK_INT(boss_body.ang.y, 0x4000);
    CHECK(chaos.flags & CHAOS2_BUSY);
    chaos.motion.current = ACTION_WALK;
    RUN(mode);
    CHECK_INT(boss_body.submode, 1); /* until he stands */
    chaos.motion.current = ACTION_STAND;
    RUN(mode);
    CHECK_INT(boss_body.submode, 2);
    CHECK_STR(shapes_on(), "00000000000011");
    do {
        RUN(mode);
        CHECK(++steps < 100);
        if (steps == 15) {
            CHECK_NEAR(chaos.motion.pace, 0.5F, 1e-3F);
            CHECK_NEAR(chaos.scale.x, 2.5F * 1.4F / 3.0F, 1e-3F);
            CHECK_NEAR(chaos.scale.y, 0.7F, 1e-3F);
            CHECK_NEAR(boss_shapes[SHAPE_PUDDLE].radius, 5.83333F, 0.01F);
        }
    } while (boss_body.submode != MODE_DONE);
    CHECK_NEAR(steps, 60, 1);
    CHECK_INT(boss_next_mode, BOSS_LEAP);
    CHECK_INT(deforms, 1);
    CHECK(!(chaos.flags & CHAOS2_BUSY));
    CHECK_INT(whirls, steps + 3);
}

TEST(he_melts_in_60_steps)
{
    begin(BOSS_MELT);
    melt_until_done(chaos2_melt);
    CHECK_INT(chaos.figures, FIGURE_PUDDLE);
    CHECK(chaos.flags & CHAOS_NO_BEADS);
    CHECK_LOG("");
}

TEST(he_forms_in_60_steps)
{
    begin(BOSS_FORM);
    chaos.flags = CHAOS_NO_BEADS;
    melt_until_done(chaos2_form);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    CHECK_INT(brain_shown, 1);
    CHECK(!(chaos.flags & CHAOS_NO_BEADS));
    CHECK_LOG("emeralds back;");
    begin(BOSS_FORM); /* before the fight he has let none go */
    boss_waiting = 1;
    melt_until_done(chaos2_form);
    CHECK_LOG("");
}

static NJS_MATRIX stack[16];
static int balls;

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &chaos2_ball_object);
    balls++;
}

TEST(the_puddle_gathers_into_a_ball)
{
    int i;

    begin(BOSS_GATHER);
    njInitMatrix(stack, 16, 0);
    RUN(chaos2_gather);
    CHECK_LOG("sound 15e;");
    CHECK_STR(shapes_on(), "00000000000011");
    CHECK_NEAR(chaos.scale.x, 1.4F * 59.0F / 60.0F, 1e-4F);
    CHECK_INT(chaos.figures, FIGURE_PUDDLE);
    for (i = 1; boss_body.submode != MODE_DONE; i++) {
        CHECK(i < 100);
        RUN(chaos2_gather);
    }
    CHECK_NEAR(i, 60, 1);
    CHECK_INT(balls, i - 1);
    MODES(BOSS_BOUNCE, BOSS_GATHER);
    CHECK_INT(chaos.figures, FIGURE_BALL);
}

/* ---- the spread ---------------------------------------------------------- */

static int spread_until(int submode)
{
    int steps = 0;

    do {
        chaos2_spread(&boss, &boss_motion, &chaos);
        CHECK(++steps < 500);
    } while (boss_body.submode != submode);
    return steps;
}

TEST(he_spreads_blight_and_draws_it_back)
{
    begin(BOSS_SPREAD);
    rolls[0] = 0.29F; /* twice, three times in ten */
    boss_return_mode = BOSS_LEAP;
    chaos.figures = FIGURE_BODY;
    CHECK_INT(spread_until(2), 61); /* 166 a step, as whole numbers go */
    CHECK_INT(boss_repeats, 2);
    CHECK(!(chaos.figures & FIGURE_BODY));
    CHECK_LOG("emerald 0;emerald 1;sound 154;");
    CHECK_NEAR(spread_until(4), 90, 1);
    CHECK_LOG("sound 15d;blight;blight;blight;");
    CHECK_FLOAT(child_works[0].scl.x, 1.5F);
    CHECK_FLOAT(child_works[0].scl.y, 1.0F);
    CHECK_NEAR(chaos.scale.x, 20.0F, 0.5F);
    CHECK_NEAR(chaos.scale.y, 0.7F, 0.02F);
    CHECK_NEAR(boss_shapes[SHAPE_PUDDLE].radius, 100.0F, 2.0F);
    CHECK_FLOAT(puddle_model.r, chaos.scale.x * 5.0F);
    made = 0;
    CHECK_INT(spread_until(5), 60);
    CHECK_PTR(children[made - 1].step, spread_spot_step);
    CHECK_LOG("blight;blight;sound 15d;");
    CHECK_NEAR(spread_until(6), 90, 1);
    CHECK_FLOAT(chaos.motion.pace, 0.0F);
    spread_until(2); /* the second time */
    CHECK_INT(boss_repeats, 1);
    made = 0;
    spread_until(4);
    made = 0;
    spread_until(6);
    fight_log[0] = 0;
    spread_until(7);
    CHECK(chaos.figures & FIGURE_BODY);
    CHECK_LOG("sound 15e;");
    CHECK_INT(spread_until(MODE_DONE), 61);
    MODES(BOSS_LEAP, BOSS_SPREAD);
    CHECK_LOG("emeralds back;");
    CHECK_INT(chaos.figures, FIGURE_BODY);
    CHECK_INT(brain_shown, 1);
}

TEST(seven_times_in_ten_he_spreads_once)
{
    begin(BOSS_SPREAD);
    rolls[0] = 0.31F;
    chaos2_spread(&boss, &boss_motion, &chaos);
    CHECK_INT(boss_repeats, 1);
}

/* ---- the leap ------------------------------------------------------------ */

TEST(he_leaps_away_from_player_0)
{
    int steps = 0;
    Float top = 0.0F;

    begin(BOSS_LEAP);
    rolls[0] = 0.5F; /* straight across the middle */
    hero.pos.x = 50.0F;
    RUN(chaos2_leap);
    CHECK_INT(chaos.motion.wanted, ACTION_LEAP);
    chaos.motion.current = ACTION_LEAP;
    chaos.motion.frame = 40.0F;
    RUN(chaos2_leap);
    CHECK_INT(boss_body.submode, 1);
    chaos.motion.frame = 40.1F;
    RUN(chaos2_leap);
    CHECK_INT(boss_body.submode, 2);
    CHECK_LOG("sound 151;");
    while (boss_body.submode == 2) {
        RUN(chaos2_leap);
        CHECK(++steps < 200);
        top = boss_body.pos.y > top ? boss_body.pos.y : top;
    }
    CHECK_NEAR(steps, 94, 1);
    CHECK_NEAR(top, 30.0F, 1.0F);
    CHECK_NEAR(boss_body.pos.x, -70.0F, 1.0F);
    CHECK_NEAR(boss_body.pos.z, 0.0F, 0.1F);
    CHECK_FLOAT(boss_body.pos.y, 0.0F);
    CHECK_LOG("splash 15 1.5 0;");
    RUN(chaos2_leap);
    CHECK_INT(boss_body.submode, 3);
    motion_flags |= MOTION_HOLDING;
    RUN(chaos2_leap);
    MODES(BOSS_CHASE, BOSS_LEAP);
    CHECK(!(chaos.flags & CHAOS2_BUSY));
    begin(BOSS_LEAP); /* already far, he doesn't */
    hero.pos.x = 50.1F;
    RUN(chaos2_leap);
    MODES(BOSS_CHASE, BOSS_LEAP);
    CHECK_LOG("");
}

/* ---- hurts ----------------------------------------------------------------
 */

TEST(a_hurt_asks_for_his_hit)
{
    begin(BOSS_CHASE);
    boss_body.flags = COLLISION_DAMAGED | COLLISION_TOUCHING;
    chaos2_take_hits(&boss_body);
    MODES(BOSS_HIT, BOSS_CHASE);
    CHECK_INT(boss_return_mode, BOSS_FORM);
    CHECK_STR(shapes_on(), "00000000000011");
    CHECK_LOG("sound 153;");
    CHECK(!threw);
    CHECK_INT(boss_body.flags, COLLISION_TOUCHING);
}

TEST(his_touch_throws_player_0)
{
    begin(BOSS_CHASE);
    chaos2_take_hits(&boss_body);
    CHECK(!threw);
    boss_body.flags = COLLISION_TOUCHING;
    chaos2_take_hits(&boss_body);
    CHECK(threw);
    CHECK_FLOAT(thrown.x, -1.2F);
    CHECK_FLOAT(thrown.y, 1.2F);
    CHECK_FLOAT(thrown.z, 0.0F);
    CHECK_LOG("sound 152;fade 0 7 59 6;");
    CHECK_INT(boss_next_mode, BOSS_CHASE);
    threw = FALSE;
    player_work[0] = NULL; /* a stage that ends has none */
    chaos2_take_hits(&boss_body);
    CHECK(!threw);
}
