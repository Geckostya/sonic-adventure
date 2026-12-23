/* the parts of src/player/amy.c a sweep of its modes doesn't reach, or
 * reaches without naming what it gives: her hammer's strikes, the stick that
 * winds up her spin, her dizziness, Zero's triggers, the balance spot, and
 * what the rest of the game asks of her. included by amy.c after its sweeps */
#ifndef AMY_OWN_H
#define AMY_OWN_H

static int zeros_left, zeros_appeared;
static struct zero_start zero_started;
static struct task *killed;
static int kills;
static int vibrations, vibration_power;
static int bursts;
static NJS_POINT3 burst_at;

Bool zero_appear(struct zero_start *start)
{
    zeros_appeared++;
    zero_started = *start;
    return TRUE;
}

Bool zero_leave(void)
{
    zeros_left++;
    return TRUE;
}

void task_kill(struct task *task)
{
    kills++;
    killed = task;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(freq, 15);
    CHECK_INT(time, 0);
    vibrations++;
    vibration_power = power;
}

void amy_heart_burst(NJS_POINT3 *pos, Angle ang_x, Angle ang_z)
{
    (void)ang_x;
    (void)ang_z;
    bursts++;
    burst_at = *pos;
}

/* Amy standing on the floor away from the wall, with nothing made yet */
static struct player *amy_begin(int mode, int action)
{
    struct player *record = character_start(amy_step, CHARACTER_AMY);

    work.mode = (Sint8)mode;
    work.flags = PLAYER_ON_LAND;
    record->anim.action = record->anim.current = (Uint16)action;
    record->anim.frame = 0.0F;
    record->upgrades = 0;
    made = 0;
    heard = 0;
    zeros_left = zeros_appeared = 0;
    kills = vibrations = bursts = 0;
    killed = NULL;
    memset(&zero_started, 0, sizeof zero_started);
    return record;
}

static Uint32 sound_of(int se)
{
    Uint32 was = heard;
    Uint32 one;

    heard = 0;
    sound_play(se, 0, 0, 0);
    one = heard;
    heard = was;
    return one;
}

/* ---- her hammer ----------------------------------------------------------- */

static void check_shock(int at, Float x, Float y, int timer, int kind)
{
    CHECK(made_steps[at] == amy_shock_step);
    CHECK_INT(made_levels[at], 6);
    CHECK_NEAR(made_works[at].pos.x, x, 1e-3F);
    CHECK_NEAR(made_works[at].pos.y, y, 1e-3F);
    CHECK_INT(made_works[at].timer, timer);
    CHECK_INT(made_works[at].tick, kind);
}

TEST(her_hammer_strikes_once_as_it_comes_down)
{
    static const struct {
        Float frame;
        int strikes;
    } cases[] = {{2.9F, 0}, {3.0F, 1}, {3.9F, 1}, {4.0F, 0}};
    int i;

    for (i = 0; i < 4; i++) {
        struct player *record = amy_begin(AMY_HAMMER, ACTION_HAMMER);

        work.pos.x = 2.0F;
        record->anim.frame = cases[i].frame;
        amy_choose_mode(&work, &motion, record);
        CHECK_INT(made, cases[i].strikes);
        CHECK_INT(vibrations, cases[i].strikes);
        CHECK_INT(bursts, cases[i].strikes);
        CHECK_FLOAT(HAMMER_AIM(record), 1.0F);
        if (cases[i].strikes) {
            check_shock(0, 17.0F, 0.0F, 10, SHOCK_WAVE);
            CHECK_INT(vibration_power, 3);
            CHECK_NEAR(burst_at.x, 17.0F, 1e-3F);
            CHECK_INT(heard, sound_of(SE_HAMMER));
        }
    }
}

TEST(the_long_hammer_sounds_its_own_strike)
{
    struct player *record = amy_begin(AMY_HAMMER, ACTION_HAMMER);

    record->upgrades = PLAYER_AMY_LONG_HAMMER;
    record->anim.frame = HAMMER_STRIKE_FRAME;
    amy_choose_mode(&work, &motion, record);
    CHECK_INT(heard, sound_of(SE_LONG_HAMMER));
}

TEST(with_no_task_to_be_had_the_strike_still_sounds)
{
    struct player *record = amy_begin(AMY_HAMMER, ACTION_HAMMER);

    tasks_refused = TRUE;
    record->anim.frame = HAMMER_STRIKE_FRAME;
    amy_choose_mode(&work, &motion, record);
    CHECK_INT(bursts, 0);
    CHECK_INT(vibrations, 1);
    CHECK_INT(heard, sound_of(SE_HAMMER));
}

TEST(her_hammer_shrinks_as_the_swing_ends)
{
    struct player *record = amy_begin(AMY_HAMMER, ACTION_HAMMER_END);

    HAMMER_AIM(record) = 1.0F;
    amy_choose_mode(&work, &motion, record);
    CHECK_FLOAT(HAMMER_AIM(record), 0.0F);
    CHECK_INT(made, 0);
}

TEST(two_frames_before_the_jumps_swing_ends_she_leaps)
{
    int k;

    for (k = 0; k < 2; k++) {
        struct player *record = amy_begin(AMY_HAMMER_JUMP, ACTION_HAMMER_JUMP);
        Float frames =
            (Float)amy_actions[ACTION_HAMMER_JUMP].action->motion->nbFrame;

        record->upgrades = k ? PLAYER_AMY_LONG_HAMMER : 0;
        record->anim.frame = frames - 2.1F;
        amy_choose_mode(&work, &motion, record);
        CHECK_INT(made, 0);
        CHECK_FLOAT(HAMMER_AIM(record), 1.0F);
        CHECK(record->speed.y < 0.5F);
        record->anim.frame = frames - 2.0F;
        amy_choose_mode(&work, &motion, record);
        CHECK_INT(made, 1);
        check_shock(0, 15.0F, 0.0F, 10, SHOCK_WAVE);
        CHECK_INT(vibration_power, 6);
        CHECK_FLOAT(record->speed.y, record->consts.jump_speed * 1.9F);
        CHECK_INT(heard, sound_of(k ? SE_LONG_HAMMER : SE_HAMMER));
    }
}

TEST(the_leap_ends_walking_or_landing_on_the_ground)
{
    int action;

    for (action = ACTION_HAMMER_LEAP; action <= ACTION_HAMMER_LEAP_4;
         action++) {
        struct player *record = amy_begin(AMY_HAMMER_JUMP, action);

        HAMMER_AIM(record) = 1.0F;
        motion.aim.x = 0x120;
        motion.aim.z = 0x340;
        record->speed.x = 0.0F;
        amy_choose_mode(&work, &motion, record);
        CHECK_FLOAT(HAMMER_AIM(record), 0.0F);
        CHECK_INT(work.ang.x, 0x120);
        CHECK_INT(work.ang.z, 0x340);
        CHECK_INT(record->anim.action, ACTION_LAND);

        record = amy_begin(AMY_HAMMER_JUMP, action);
        record->speed.x = 2.0F;
        pad_sticks[0].stroke = 1.0F;
        amy_choose_mode(&work, &motion, record);
        CHECK_INT(work.mode, AMY_WALK);

        record = amy_begin(AMY_HAMMER_JUMP, action);
        work.flags = 0;
        amy_choose_mode(&work, &motion, record);
        CHECK_INT(work.mode, AMY_HAMMER_JUMP);
        CHECK_INT(record->anim.action, action);
    }
}

TEST(a_shock_starts_its_kind_until_its_timer_ends)
{
    static struct task shock;
    static struct task_work shock_work;
    int kind;

    for (kind = SHOCK_RING; kind <= SHOCK_KINDS; kind++) {
        amy_begin(AMY_STAND, ACTION_STAND);
        shock.work = &shock_work;
        memset(&shock_work, 0, sizeof shock_work);
        shock_work.timer = 3;
        shock_work.tick = (Uint8)kind;
        shock_work.pos.x = 5.0F;
        shock_work.ang.x = 0x111;
        shock_work.ang.y = 0x222;
        shock_work.ang.z = 0x333;
        amy_shock_step(&shock);
        amy_shock_step(&shock);
        CHECK_INT(made, kind == SHOCK_KINDS ? 0 : 2);
        CHECK_INT(kills, 0);
        if (kind != SHOCK_KINDS) {
            CHECK(made_steps[1] == (kind == SHOCK_RING ? amy_shock_ring_step
                                                       : amy_shock_wave_step));
            CHECK_FLOAT(made_works[1].pos.x, 5.0F);
            CHECK_INT(made_works[1].ang.x, 0x111);
            CHECK_INT(made_works[1].ang.y, 0);
            CHECK_INT(made_works[1].ang.z, 0x333);
        }
        amy_shock_step(&shock);
        CHECK_INT(kills, 1);
        CHECK_PTR(killed, &shock);
        CHECK_INT(made, kind == SHOCK_KINDS ? 0 : 2);
    }
}

TEST(her_hammers_scale_is_set_or_grown_to_and_let_go)
{
    struct player *record = amy_begin(AMY_STAND, ACTION_STAND);

    HAMMER_SCALE(record) = 0.25F;
    CHECK_INT(amy_grow_hammer(0, 2.0F), TRUE);
    CHECK_INT(HAMMER_AIM_HELD(record), TRUE);
    CHECK_FLOAT(HAMMER_AIM(record), 2.0F);
    CHECK_FLOAT(HAMMER_SCALE(record), 0.25F);
    CHECK_INT(amy_grow_hammer(0, 0.0F), TRUE);
    CHECK_INT(HAMMER_AIM_HELD(record), FALSE);
    CHECK_FLOAT(HAMMER_AIM(record), 2.0F);
    CHECK_INT(amy_set_hammer_scale(0, 3.0F), TRUE);
    CHECK_INT(HAMMER_AIM_HELD(record), TRUE);
    CHECK_FLOAT(HAMMER_AIM(record), 3.0F);
    CHECK_FLOAT(HAMMER_SCALE(record), 3.0F);
    CHECK_INT(amy_set_hammer_scale(0, -1.0F), TRUE);
    CHECK_INT(HAMMER_AIM_HELD(record), FALSE);
    CHECK_FLOAT(HAMMER_SCALE(record), 3.0F);
    CHECK_INT(amy_set_hammer_scale(3, 1.0F), FALSE);
    CHECK_INT(amy_grow_hammer(3, 1.0F), FALSE);
}

/* ---- the stick that winds up her spin ----------------------------------------- */

static void stick_to(Angle at)
{
    pad_records[0].x1 = (Sint16)(120.0F * njCos(at));
    pad_records[0].y1 = (Sint16)(120.0F * njSin(at));
}

TEST(a_stick_spun_either_way_winds_up_her_spin)
{
    int way;

    for (way = -1; way <= 1; way += 2) {
        struct player *record = amy_begin(AMY_HAMMER_SPIN, ACTION_STAND);
        int steps = 0;
        Bool up = FALSE;
        Angle at = 0;

        while (!up && steps < 100) {
            stick_to(at);
            up = amy_spin_stick(&work, record);
            /* turns of 16 and 20 in turn: the same turn twice starts over */
            at += way * (steps & 1 ? 0x1400 : 0x1000);
            steps++;
        }
        CHECK(up);
        CHECK(STICK_SPIN(record) >= WIND_UP_SPIN);
        CHECK(steps >= 7 && steps <= 9);
        CHECK(way > 0 ? STICK_TURN(record) > 0 : STICK_TURN(record) < 0);
    }
}

static struct player *stick_after_two(void)
{
    struct player *record = amy_begin(AMY_HAMMER_SPIN, ACTION_STAND);

    stick_to(0);
    CHECK_INT(amy_spin_stick(&work, record), FALSE);
    CHECK_INT(STICK_HEADING_KNOWN(record), TRUE);
    CHECK_INT(STICK_SPIN(record), 0);
    stick_to(0x1080);
    CHECK_INT(amy_spin_stick(&work, record), FALSE);
    CHECK_INT(STICK_SPIN(record), 4);
    return record;
}

TEST(a_stick_held_still_unwinds_two_a_step_to_none)
{
    struct player *record = stick_after_two();

    amy_spin_stick(&work, record);
    CHECK_INT(STICK_SPIN(record), 2);
    CHECK_INT(STICK_HEADING_KNOWN(record), TRUE);
    amy_spin_stick(&work, record);
    CHECK_INT(STICK_SPIN(record), 0);
}

TEST(a_stick_let_go_turned_back_or_too_far_starts_over)
{
    struct player *record = stick_after_two();

    stick_to(0x0080);
    amy_spin_stick(&work, record);
    CHECK_INT(STICK_SPIN(record), 0);
    CHECK_INT(STICK_HEADING_KNOWN(record), FALSE);

    record = stick_after_two();
    stick_to(0x5080);
    amy_spin_stick(&work, record);
    CHECK_INT(STICK_SPIN(record), 0);
    CHECK_INT(STICK_HEADING_KNOWN(record), FALSE);

    record = stick_after_two();
    pad_records[0].x1 = 12; /* 12 << 8 is the dead zone's edge */
    pad_records[0].y1 = -12;
    amy_spin_stick(&work, record);
    CHECK_INT(STICK_SPIN(record), 0);
    CHECK_INT(STICK_TURN(record), 0);
    CHECK_INT(STICK_HEADING_KNOWN(record), FALSE);

    record = stick_after_two();
    pad_records[0].x1 = 13;
    pad_records[0].y1 = 0;
    amy_spin_stick(&work, record);
    CHECK_INT(STICK_HEADING_KNOWN(record), FALSE);
    amy_spin_stick(&work, record);
    CHECK_INT(STICK_HEADING_KNOWN(record), TRUE);
}

/* ---- the spin and the dizziness ----------------------------------------------- */

TEST(her_spin_rings_every_eighth_step_and_leaves_her_dizzy)
{
    struct player *record = amy_begin(AMY_HAMMER_SPIN, ACTION_SPIN);

    pad_records[0].on = pad_action_buttons;
    SPIN_STEPS(record) = 6;
    amy_choose_mode(&work, &motion, record);
    CHECK_FLOAT(HAMMER_AIM(record), 1.5F);
    CHECK_INT(made, 0);
    amy_choose_mode(&work, &motion, record);
    CHECK_INT(SPIN_STEPS(record), 8);
    CHECK_INT(made, 1);
    check_shock(0, 0.0F, record->consts.height * 0.5F, 4, SHOCK_RING);
    CHECK_INT(vibration_power, 1);

    made = 0;
    SPIN_STEPS(record) = 299;
    record->speed.x = 1.0F;
    amy_choose_mode(&work, &motion, record);
    CHECK_INT(record->anim.action, ACTION_SPIN);
    CHECK_INT(made, 0);
    amy_choose_mode(&work, &motion, record);
    CHECK_INT(record->anim.action, ACTION_DIZZY);
    CHECK_FLOAT(record->speed.x, 0.0F);
    CHECK_INT(SPIN_STEPS(record), 0);
    CHECK(made_steps[0] == amy_chicks_step);
}

TEST(a_press_shortens_the_first_half_of_her_dizziness)
{
    static const struct {
        int steps;
        Uint32 press;
        int after;
    } cases[] = {{10, 0, 11}, {10, 0x2, 29}, {10, 0x4, 29}, {149, 0x2, 168},
                 {150, 0x2, 151}, {299, 0, 300}};
    int i;

    for (i = 0; i < 6; i++) {
        struct player *record = amy_begin(AMY_HAMMER_SPIN, ACTION_DIZZY);
        Float left = 1.0F - ((Float)cases[i].after / 300.0F);

        SPIN_STEPS(record) = cases[i].steps;
        pad_records[0].press = cases[i].press;
        record->speed.x = 0.0F;
        amy_choose_mode(&work, &motion, record);
        CHECK_INT(SPIN_STEPS(record), cases[i].after);
        CHECK_INT(record->anim.action, ACTION_DIZZY);
        CHECK_NEAR(amy_actions[ACTION_DIZZY].speed, (left * 0.5F) + 0.3F,
                   1e-4F);
        CHECK_FLOAT(HAMMER_AIM(record), 0.0F);
    }
}

TEST(her_dizziness_ends_standing_and_staggers_her_walk)
{
    struct player *record = amy_begin(AMY_HAMMER_SPIN, ACTION_DIZZY);
    Float left = 1.0F - (33.0F / 300.0F);
    Float share = (left * 0.5F) + 0.5F;

    SPIN_STEPS(record) = 300;
    amy_choose_mode(&work, &motion, record);
    CHECK_INT(work.mode, AMY_STAND);

    record = amy_begin(AMY_HAMMER_SPIN, ACTION_DIZZY);
    SPIN_STEPS(record) = 32;
    record->speed.x = 1.0F;
    amy_choose_mode(&work, &motion, record);
    CHECK_INT(record->anim.action, ACTION_DIZZY_WALK);
    CHECK_NEAR(record->speed.x,
               1.0F - (share * fabsf(njSin(33 << 9)) * 0.8F), 1e-4F);
    CHECK_NEAR(record->speed.z, share * njCos(33 << 9) * 0.3F, 1e-4F);

    /* too slow to stagger, she still walks */
    record = amy_begin(AMY_HAMMER_SPIN, ACTION_DIZZY);
    SPIN_STEPS(record) = 32;
    record->speed.x = 0.17F;
    record->speed.z = 0.0F;
    amy_choose_mode(&work, &motion, record);
    CHECK_FLOAT(record->speed.x, 0.17F);
    CHECK_FLOAT(record->speed.z, 0.0F);
    CHECK_INT(record->anim.action, ACTION_DIZZY_WALK);
}

TEST(dizzy_she_turns_past_her_heading_or_the_sticks)
{
    struct player *record = amy_begin(AMY_HAMMER_SPIN, ACTION_DIZZY);

    SPIN_STEPS(record) = 4;
    work.ang.y = 0x100;
    amy_dizzy_turn(&work, &motion, record);
    CHECK_INT(motion.aim.y, 0x1100);
    CHECK_INT(work.ang.y, 0x110);
    pad_sticks[0].stroke = 1.0F;
    pad_records[0].x1 = 0;
    pad_records[0].y1 = 100;
    camera_work->ang.y = 0x500;
    amy_dizzy_turn(&work, &motion, record);
    CHECK_NEAR((Float)(Uint16)motion.aim.y, (Float)(0x4000 + 0x1000 - 0x500),
               2.0F);
    CHECK_INT(work.ang.y, 0x120);
    work.flags |= PLAYER_EVENT_DRIVEN;
    motion.aim.y = 7;
    amy_dizzy_turn(&work, &motion, record);
    CHECK_INT(motion.aim.y, 7);
    CHECK_INT(work.ang.y, 0x120);
}

/* ---- what the game asks of her --------------------------------------------- */

TEST(her_action_is_told_by_her_mode)
{
    static const struct {
        int mode, told;
    } cases[] = {
        {AMY_STAND, 0},
        {AMY_HURT, AMY_RECOILING},
        {AMY_TAKE_DRUM, AMY_TAKING_DRUM},
        {AMY_SET_DRUM, AMY_SETTING_DRUM},
        {AMY_HANDLE, AMY_HOLDING_HANDLE},
        {AMY_HAMMER_SPIN, AMY_SPINNING},
        {AMY_BALANCE, AMY_BALANCING},
        {AMY_HAMMER_JUMP, AMY_HAMMER_JUMPING},
        {AMY_AIR_HAMMER, AMY_AIR_HAMMERING},
    };
    struct player *record;
    int i;

    for (i = 0; i < 9; i++) {
        record = amy_begin(cases[i].mode, ACTION_STAND);
        CHECK_INT(amy_get_action(0), cases[i].told);
        record->anim.action = ACTION_DIZZY;
        CHECK_INT(amy_get_action(0), AMY_DIZZY);
        record->anim.action = ACTION_DIZZY_WALK;
        CHECK_INT(amy_get_action(0), AMY_DIZZY);
    }
    CHECK_INT(amy_get_action(1), 0);
    PLAYER_VARS(&work)->character = CHARACTER_SONIC;
    CHECK_INT(amy_get_action(0), 0);
}

/* a defect of the game's: whoever is asked, the dizziness is player 0's */
TEST(player_noughts_dizziness_is_told_of_anyone)
{
    static struct task_work second;
    struct player *record = amy_begin(AMY_STAND, ACTION_DIZZY);

    (void)record;
    second = work;
    player_work[1] = &second;
    CHECK_INT(amy_get_action(1), AMY_DIZZY);
    player_work[1] = NULL;
}

TEST(her_drum_is_told_of_only_as_amy)
{
    struct player *record = amy_begin(AMY_STAND, ACTION_STAND);

    CHECK_INT(amy_carries_drum(0), FALSE);
    HAS_DRUM(record) = TRUE;
    CHECK_INT(amy_carries_drum(0), TRUE);
    CHECK_INT(amy_carries_drum(1), FALSE);
    PLAYER_VARS(&work)->character = CHARACTER_BIG;
    CHECK_INT(amy_carries_drum(0), FALSE);
}

TEST(calls_gather_until_her_step_ends)
{
    struct player *record = amy_begin(AMY_STAND, ACTION_STAND);

    CHECK_INT(amy_call_to_handle(), TRUE);
    CHECK_INT(CALLS(record), CALL_HANDLE);
    CHECK_INT(amy_call_hidden(), TRUE);
    CHECK_INT(CALLS(record), CALL_HANDLE | CALL_HIDDEN);
    amy_step(&player_task);
    CHECK_INT(CALLS(record), 0);
    player_clear_slots();
    CHECK_INT(amy_call_to_handle(), FALSE);
    CHECK_INT(amy_call_hidden(), FALSE);
}

/* ---- Zero's triggers ------------------------------------------------------- */

TEST(final_egg_stands_zero_and_makes_it_leave_by_her)
{
    amy_begin(AMY_STAND, ACTION_STAND);
    stage_act = STAGE_ACT(STAGE_FINAL, 0);
    amy_create_zero_triggers();
    CHECK_INT(zeros_appeared, 1);
    CHECK_INT(zero_started.how, ZERO_STAND);
    CHECK_FLOAT(zero_started.pos.x, 170.0F);
    CHECK_FLOAT(zero_started.pos.y, -160.0F);
    CHECK_FLOAT(zero_started.pos.z, 550.0F);
    CHECK_INT(made, 1);
    CHECK_INT(made_flags[0], TASK_WORK);
    CHECK_INT(made_levels[0], 3);
    CHECK_FLOAT(made_works[0].pos.z, -1563.0F);
    work.pos = made_works[0].pos;
    work.pos.x += 80.0F;
    made_steps[0](&made_tasks[0]);
    CHECK_INT(zeros_left, 0);
    CHECK_INT(kills, 0);
    work.pos.x -= 0.5F;
    made_steps[0](&made_tasks[0]);
    CHECK_INT(zeros_left, 1);
    CHECK_PTR(killed, &made_tasks[0]);
}

TEST(twinkle_park_brings_zero_in_toward_her)
{
    amy_begin(AMY_STAND, ACTION_STAND);
    stage_act = STAGE_ACT(STAGE_TWINKLE, 1);
    amy_create_zero_triggers();
    CHECK_INT(zeros_appeared, 0);
    CHECK_INT(made, 1);
    work.pos = made_works[0].pos;
    work.pos.z += 80.0F;
    made_steps[0](&made_tasks[0]);
    CHECK_INT(zeros_appeared, 0);
    work.pos.z -= 1.0F;
    made_steps[0](&made_tasks[0]);
    CHECK_INT(zeros_appeared, 1);
    CHECK_INT(zero_started.how, ZERO_LEAP);
    CHECK_FLOAT(zero_started.pos.x, 207.0F);
    CHECK_FLOAT(zero_started.pos.y, -14.0F);
    CHECK_FLOAT(zero_started.pos.z, -657.0F);
    CHECK_FLOAT(zero_started.target.x, work.pos.x);
    CHECK_FLOAT(zero_started.target.z, work.pos.z);
    CHECK_INT(kills, 1);
}

TEST(the_triggers_end_without_her_and_other_acts_have_none)
{
    static const Uint16 acts[] = {STAGE_ACT(STAGE_FINAL, 0),
                                  STAGE_ACT(STAGE_TWINKLE, 1)};
    int i;

    for (i = 0; i < 2; i++) {
        amy_begin(AMY_STAND, ACTION_STAND);
        stage_act = acts[i];
        amy_create_zero_triggers();
        zeros_appeared = 0;
        player_work[0] = NULL;
        made_steps[0](&made_tasks[0]);
        CHECK_INT(kills, 1);
        CHECK_INT(zeros_appeared + zeros_left, 0);

        amy_begin(AMY_STAND, ACTION_STAND);
        stage_act = acts[i];
        tasks_refused = TRUE;
        amy_create_zero_triggers();
        CHECK_INT(made, 0);
    }
    amy_begin(AMY_STAND, ACTION_STAND);
    stage_act = STAGE_ACT(STAGE_TWINKLE, 0);
    amy_create_zero_triggers();
    CHECK_INT(made + zeros_appeared, 0);
}

/* ---- the balance spot -------------------------------------------------------- */

static struct player *spot_begin(void)
{
    struct player *record = amy_begin(AMY_STAND, ACTION_STAND);

    stage_act = STAGE_ACT(STAGE_SHELTER, 0);
    amy_create_balance_spot();
    CHECK_INT(made, 1);
    work.pos.x = -36.0F;
    work.pos.y = 16.0F;
    work.pos.z = -205.0F;
    return record;
}

TEST(the_balance_spot_calls_her_within_its_reach)
{
    static const struct {
        Float x, y;
        int calls;
    } cases[] = {{0.0F, 0.0F, CALL_BALANCE}, {5.9F, 0.0F, CALL_BALANCE},
                 {6.0F, 0.0F, 0},            {0.0F, 1.9F, CALL_BALANCE},
                 {0.0F, -2.0F, 0},           {0.0F, 2.0F, 0}};
    int i;

    for (i = 0; i < 6; i++) {
        struct player *record = spot_begin();

        work.pos.x += cases[i].x;
        work.pos.y += cases[i].y;
        made_steps[0](&made_tasks[0]);
        CHECK_INT(CALLS(record), cases[i].calls);
        CHECK_INT(kills, 0);
    }
}

TEST(balancing_she_is_held_on_the_spot_and_left_alone_a_while_after)
{
    struct player *record = spot_begin();
    int i;

    work.mode = AMY_BALANCE;
    work.pos.x += 3.0F;
    record->speed.x = record->speed.y = record->speed.z = 1.0F;
    made_steps[0](&made_tasks[0]);
    CHECK_FLOAT(work.pos.x, -36.0F);
    CHECK_FLOAT(record->speed.x, 0.0F);
    CHECK_FLOAT(record->speed.y, 0.0F);
    CHECK_FLOAT(record->speed.z, 0.0F);
    CHECK_INT(made_works[0].timer, SPOT_WAIT);
    work.mode = AMY_FALL;
    CALLS(record) = 0;
    for (i = 0; i < SPOT_WAIT; i++) {
        made_steps[0](&made_tasks[0]);
        CHECK_INT(CALLS(record), 0);
    }
    made_steps[0](&made_tasks[0]);
    CHECK_INT(CALLS(record), CALL_BALANCE);
}

TEST(the_balance_spot_is_hot_shelters_alone)
{
    spot_begin();
    stage_act = STAGE_ACT(STAGE_SHELTER, 1);
    made_steps[0](&made_tasks[0]);
    CHECK_INT(kills, 1);
    made = 0;
    amy_create_balance_spot();
    CHECK_INT(made, 0);
    spot_begin();
    player_work[0] = NULL;
    made_steps[0](&made_tasks[0]);
    CHECK_INT(kills, 1);
}

/* ---- the afterimages of her swing ------------------------------------------- */

TEST(an_afterimage_keeps_her_swing_and_ends_on_its_fourth_step)
{
    struct player *record = amy_begin(AMY_HAMMER, ACTION_HAMMER);
    Uint32 before;

    work.pos.x = 9.0F;
    work.ang.y = 0x700;
    record->anim.frame = 5.0F;
    HAMMER_SCALE(record) = 1.25F;
    amy_afterimage_create(&work, record);
    CHECK_INT(made, 1);
    CHECK_INT(made_levels[0], 6);
    CHECK_FLOAT(made_works[0].pos.x, 9.0F);
    CHECK_INT(made_works[0].ang.y, 0x700);
    CHECK_INT(made_works[0].timer, ACTION_HAMMER);
    CHECK_FLOAT(AFTERIMAGE_VARS(&made_works[0])->frame, 5.0F);
    CHECK_FLOAT(AFTERIMAGE_VARS(&made_works[0])->hammer_scale, 1.25F);
    CHECK_FLOAT(AFTERIMAGE_VARS(&made_works[0])->height,
                record->consts.height);
    before = shown;
    made_steps[0](&made_tasks[0]);
    CHECK_INT(shown, before);
    made_steps[0](&made_tasks[0]);
    CHECK(shown != before);
    before = shown;
    made_steps[0](&made_tasks[0]);
    CHECK(shown != before);
    CHECK_INT(kills, 0);
    before = shown;
    made_steps[0](&made_tasks[0]);
    CHECK_INT(kills, 1);
    CHECK_INT(shown, before);
    tasks_refused = TRUE;
    amy_afterimage_create(&work, record);
}

/* ---- her drum -------------------------------------------------------------- */

TEST(her_drum_is_drawn_by_what_she_does_with_it)
{
    struct player *record = amy_begin(AMY_STAND, ACTION_STAND);
    Uint32 before = shown;

    CHECK_INT(amy_draw_drum(&work, &motion, record), FALSE);
    CHECK_INT(shown, before);
    HAS_DRUM(record) = TRUE;
    record->anim.frame = 40.0F;
    shown = 0;
    CHECK_INT(amy_draw_drum(&work, &motion, record), TRUE);
    before = shown;
    record->anim.frame = 8.0F;
    shown = 0;
    amy_draw_drum(&work, &motion, record);
    CHECK_INT(shown, before);
    work.mode = AMY_TAKE_DRUM;
    record->anim.action = ACTION_TAKE_DRUM;
    shown = 0;
    CHECK_INT(amy_draw_drum(&work, &motion, record), FALSE);
    before = shown;
    record->anim.action = ACTION_RAISE_DRUM;
    record->anim.frame = 0.0F;
    shown = 0;
    amy_draw_drum(&work, &motion, record);
    CHECK_INT(shown, before);
    /* any other action shows it raised, at the last frame */
    record->anim.action = ACTION_STAND;
    shown = 0;
    amy_draw_drum(&work, &motion, record);
    before = shown;
    record->anim.action = ACTION_SET_DRUM;
    record->anim.frame = 29.0F;
    shown = 0;
    amy_draw_drum(&work, &motion, record);
    CHECK_INT(shown, before);
    work.mode = AMY_SET_DRUM;
    DRUM_FRAME(record) = 29.0F;
    record->anim.frame = 3.0F;
    shown = 0;
    CHECK_INT(amy_draw_drum(&work, &motion, record), FALSE);
    CHECK_INT(shown, before);
}

#endif
