/* src/player/target.c: what a falling player steers onto, what players
 * hold, and invincibility */
#include <stdlib.h>

static int randoms[2];
static int random_next;

static int test_rand(void)
{
    return randoms[random_next++ % 2];
}

#include "check.h"
#include "fakes/xmtrx.h"

#define rand test_rand
#include "player/target.c"
#undef rand

#define UNIT (RAND_MAX + 1)

static struct task_work work, second;
static struct task_motion motion;
static struct player record, second_record;
static struct task made, carried;
static struct task_work made_work, carried_work;
static Bool no_task;
static int kills, rolls;
static Angle stick;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 0);
    made.work = &made_work;
    made.step = step;
    return no_task ? NULL : &made;
}

void task_kill(struct task *of)
{
    CHECK_PTR(of, &made);
    kills++;
}

static void *freed;

void *heap_calloc(int count, int size)
{
    return calloc(count, size);
}

void heap_free(void *mem)
{
    freed = mem;
    free(mem);
}

Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

Angle angle_distance(Angle from, Angle to)
{
    int turn = (Sint16)(to - from);

    return turn < 0 ? -turn : turn;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 turn = (Sint16)(to - from);

    if (turn > step) {
        return from + step;
    }
    return turn < -step ? from - step : to;
}

/* the stick turns him and sets his aim */
void player_turn_to_stick(struct task_work *of, struct task_motion *moved,
                          struct player *whose)
{
    CHECK_PTR(whose, &record);
    of->ang.y = 0x5555;
    moved->aim.y = stick;
}

void player_accel_roll(struct task_work *of, struct task_motion *moved,
                       struct player *whose)
{
    rolls++;
}

/* player 0 100 up, facing +x, falling 1 faster each step */
static void setup(void)
{
    memset(&work, 0, sizeof work);
    memset(&motion, 0, sizeof motion);
    memset(&record, 0, sizeof record);
    player_work[0] = &work;
    player_records[0] = &record;
    player_work[1] = NULL;
    work.pos.y = 100.0F;
    record.consts.gravity = 1.0F;
    record.consts.fall_limit = 100.0F;
    record.consts.ground_accel = 100.0F;
    record.consts.running_speed = 1.0F;
    player_targets_alloc(&record);
    stick = 0;
    motion.aim.y = 0x77;
}

static Bool steer(void)
{
    motion.accel.x = motion.accel.z = 0.0F;
    return player_steer_to_target(&work, &motion, &record);
}

TEST(invincibility_lasts_120_steps)
{
    int i;

    player_records[3] = &record;
    record.effects = 0x1;
    player_grant_invincibility(3);
    CHECK_INT(PLAYER_VARS(&made_work)->player, 3);
    for (i = 0; i < 120; i++) {
        made.step(&made);
        CHECK_INT((Uint16)record.effects, PLAYER_INVINCIBLE | 0x1);
    }
    CHECK_INT(kills, 0);
    made.step(&made);
    CHECK_INT(record.effects, 0x1);
    CHECK_INT(kills, 1);
}

TEST(invincibility_outlives_its_player_quietly)
{
    int i;

    player_records[0] = NULL;
    player_grant_invincibility(0);
    for (i = 0; i < 121; i++) {
        made.step(&made);
    }
    CHECK_INT(kills, 1);
    no_task = TRUE;
    PLAYER_VARS(&made_work)->player = 5;
    player_grant_invincibility(0);
    CHECK_INT(PLAYER_VARS(&made_work)->player, 5);
}

TEST(a_player_past_the_table_is_taken_as_player_0)
{
    player_grant_invincibility(7);
    CHECK_INT(PLAYER_VARS(&made_work)->player, 7);
    player_grant_invincibility(8);
    CHECK_INT(PLAYER_VARS(&made_work)->player, 0);
    player_grant_invincibility(255);
    CHECK_INT(PLAYER_VARS(&made_work)->player, 0);
}

TEST(what_is_held_is_kept_by_character)
{
    player_work[0] = &work;
    player_work[1] = &second;
    PLAYER_VARS(&work)->character = 2;
    PLAYER_VARS(&second)->character = 5;
    player_set_held_kind(0, 7);
    player_set_held_kind(1, -3);
    CHECK_INT(player_get_held_kind(0), 7);
    CHECK_INT(player_get_held_kind(1), -3);
    CHECK_INT(player_held_kinds[2], 7);
    PLAYER_VARS(&second)->character = 2;
    CHECK_INT(player_get_held_kind(1), 7);
}

TEST(a_task_handed_over_is_asked_for)
{
    player_work[1] = &second;
    second.flags = 1;
    player_hand_task(1, &carried);
    CHECK_INT(second.flags, PLAYER_REQUEST | 1);
    CHECK_INT(second.submode, PLAYER_MODE_HOLD);
    CHECK_PTR(PLAYER_VARS(&second)->arg.carry, &carried);
}

TEST(a_drop_lets_go_of_what_is_held)
{
    setup();
    carried.work = &carried_work;
    carried_work.flags = CARRY_HELD | 2;
    record.held = &carried;
    player_drop_held(0);
    CHECK_PTR(record.held, &carried);
    work.flags = PLAYER_HOLDING | 1;
    player_drop_held(0);
    CHECK_PTR(record.held, NULL);
    CHECK_INT(work.flags, 1);
    CHECK_INT(carried_work.flags, 2);
    work.flags = PLAYER_HOLDING;
    player_drop_held(0);
    CHECK_INT(work.flags, PLAYER_HOLDING);
    carried.work = NULL;
    record.held = &carried;
    player_drop_held(0);
    CHECK_PTR(record.held, NULL);
    player_work[0] = NULL;
    player_drop_held(0);
}

TEST(the_targets_are_freed_once)
{
    struct player_target *targets;

    setup();
    targets = record.targets;
    CHECK(targets != NULL);
    CHECK_INT(record.target_count, 0);
    player_targets_free(&record);
    CHECK_PTR(freed, targets);
    CHECK_PTR(record.targets, NULL);
    freed = NULL;
    player_targets_free(&record);
    CHECK_PTR(freed, NULL);
}

TEST(a_target_within_120_of_its_surface_is_listed)
{
    setup();
    player_add_target(0.0F, 0.0F, 0.0F, 30.0F);
    CHECK_INT(record.target_count, 1);
    CHECK_FLOAT(record.targets[0].distance, 70.0F);
    CHECK_FLOAT(record.targets[0].radius, 30.0F);
    player_add_target(0.0F, -30.0F, 0.0F, 10.0F);
    CHECK_INT(record.target_count, 2);
    player_add_target(0.0F, -30.0F, 0.0F, 9.0F);
    CHECK_INT(record.target_count, 2);
    /* one above him isn't, but one level with him is */
    player_add_target(0.0F, 100.5F, 0.0F, 9.0F);
    CHECK_INT(record.target_count, 2);
    player_add_target(3.0F, 100.0F, 4.0F, 9.0F);
    CHECK_INT(record.target_count, 3);
    CHECK_FLOAT(record.targets[2].distance, -4.0F);
    CHECK_FLOAT(record.targets[2].pos.x, 3.0F);
    CHECK_FLOAT(record.targets[2].pos.y, 100.0F);
    CHECK_FLOAT(record.targets[2].pos.z, 4.0F);
}

TEST(a_target_goes_to_the_first_player_who_can_take_it)
{
    int i;

    setup();
    player_work[1] = &second;
    player_records[1] = &second_record;
    player_targets_alloc(&second_record);
    second.pos.y = 50.0F;
    for (i = 0; i < 15; i++) {
        player_add_target(0.0F, 0.0F, 0.0F, 30.0F);
    }
    CHECK_INT(record.target_count, 15);
    CHECK_INT(second_record.target_count, 0);
    player_add_target(0.0F, 0.0F, 0.0F, 30.0F);
    CHECK_INT(record.target_count, 15);
    CHECK_INT(second_record.target_count, 1);
    CHECK_FLOAT(second_record.targets[0].distance, 20.0F);
    player_work[0] = NULL;
    player_add_target(0.0F, 0.0F, 0.0F, 30.0F);
    CHECK_INT(second_record.target_count, 2);
}

/* the fall from 100 to a target at 0 takes 14 steps */
TEST(a_short_landing_is_pushed_to_half_a_radius_short)
{
    setup();
    player_add_target(30.0F, 0.0F, 0.0F, 10.0F);
    CHECK_INT(steer(), TRUE);
    CHECK_NEAR(motion.accel.x, (30.0F - 5.0F) / 14.0F, 0.001F);
    CHECK_NEAR(motion.accel.z, 0.0F, 0.001F);
    CHECK_INT(rolls, 1);
    CHECK_INT(work.ang.y, 0);
    CHECK_INT(motion.aim.y, 0x77);
}

TEST(a_long_landing_is_pulled_to_three_quarters_short)
{
    setup();
    player_add_target(30.0F, 0.0F, 0.0F, 10.0F);
    motion.speed.x = 5.0F;
    CHECK_INT(steer(), TRUE);
    CHECK_NEAR(motion.accel.x, (30.0F - 7.5F - 70.0F) / 14.0F, 0.001F);
}

TEST(a_good_landing_stands_unless_he_runs)
{
    setup();
    player_add_target(30.0F, 0.0F, 0.0F, 10.0F);
    motion.speed.x = 2.0F;
    record.consts.running_speed = 4.5F;
    CHECK_INT(steer(), TRUE);
    CHECK_FLOAT(motion.accel.x, 0.0F);
    record.consts.running_speed = 3.5F;
    CHECK_INT(steer(), TRUE);
    CHECK_NEAR(motion.accel.x, (30.0F - 10.0F - 28.0F) / 14.0F, 0.001F);
}

TEST(steering_is_held_within_his_acceleration)
{
    setup();
    record.consts.ground_accel = 0.5F;
    player_add_target(30.0F, 0.0F, 0.0F, 10.0F);
    CHECK_INT(steer(), TRUE);
    CHECK_FLOAT(motion.accel.x, 0.5F);
    motion.speed.x = 5.0F;
    CHECK_INT(steer(), TRUE);
    CHECK_FLOAT(motion.accel.x, -0.5F);
    work.ang.y = stick = 0x4000;
    record.target_count = 0;
    motion.speed.x = 0.0F;
    player_add_target(0.0F, 0.0F, 30.0F, 10.0F);
    CHECK_INT(steer(), TRUE);
    CHECK_FLOAT(motion.accel.z, 0.5F);
    motion.speed.z = 5.0F;
    CHECK_INT(steer(), TRUE);
    CHECK_FLOAT(motion.accel.z, -0.5F);
}

TEST(the_fall_obeys_his_drag_and_his_limit)
{
    setup();
    /* at a limit of 10 it takes 15 steps: 55 in the first 10, then 5 more */
    record.consts.fall_limit = 10.0F;
    player_add_target(30.0F, 0.0F, 0.0F, 10.0F);
    CHECK_INT(steer(), TRUE);
    CHECK_NEAR(motion.accel.x, 25.0F / 15.0F, 0.001F);
    /* a full drag along x stops him at once, so he lands as if at rest */
    record.consts.air_resist = -1.0F;
    motion.speed.x = 5.0F;
    CHECK_INT(steer(), TRUE);
    CHECK_NEAR(motion.accel.x, 25.0F / 15.0F, 0.001F);
    /* and a full drag along y leaves him 1 a step: 100 steps */
    record.consts.resist.y = -1.0F;
    CHECK_INT(steer(), TRUE);
    CHECK_NEAR(motion.accel.x, 25.0F / 100.0F, 0.001F);
}

TEST(a_fall_past_120_steps_gives_up)
{
    setup();
    record.consts.gravity = 0.0F;
    player_add_target(30.0F, 0.0F, 0.0F, 10.0F);
    CHECK_INT(steer(), FALSE);
    CHECK_FLOAT(motion.accel.x, 0.0F);
    CHECK_INT(rolls, 0);
    motion.speed.y = -100.0F / 120.0F - 0.001F;
    CHECK_INT(steer(), TRUE);
    motion.speed.y = -100.0F / 122.0F;
    CHECK_INT(steer(), FALSE);
}

TEST(the_fall_ends_at_the_targets_own_height)
{
    /* the known fault: his height above the target is held against the
     * target's own height, so at a target 50 up the fall takes 1 step */
    setup();
    player_add_target(30.0F, 50.0F, 0.0F, 10.0F);
    CHECK_INT(steer(), TRUE);
    CHECK_NEAR(motion.accel.x, 25.0F, 0.001F);
}

TEST(steering_needs_the_target_and_the_stick_ahead)
{
    setup();
    CHECK_INT(steer(), FALSE);
    player_add_target(30.0F, 0.0F, 0.0F, 10.0F);
    work.ang.y = 0x1800;
    CHECK_INT(steer(), TRUE);
    work.ang.y = 0x1802;
    CHECK_INT(steer(), FALSE);
    work.ang.y = -0x1802;
    CHECK_INT(steer(), FALSE);
    work.ang.y = 0;
    stick = 0x1800;
    CHECK_INT(steer(), TRUE);
    stick = 0x1802;
    CHECK_INT(steer(), FALSE);
    CHECK_INT(work.ang.y, 0);
    CHECK_INT(motion.aim.y, 0x77);
    stick = -0x1802;
    CHECK_INT(steer(), FALSE);
    stick = 0;
    /* he must have been outside it, and still be above it */
    record.targets[0].distance = -0.1F;
    CHECK_INT(steer(), FALSE);
    record.targets[0].distance = 0.0F;
    CHECK_INT(steer(), TRUE);
    work.pos.y = -1.0F;
    CHECK_INT(steer(), FALSE);
}

TEST(a_target_nearly_ahead_turns_him_to_it)
{
    setup();
    player_add_target(30.0F, 0.0F, 0.0F, 10.0F);
    work.ang.y = 0xf00;
    CHECK_INT(steer(), TRUE);
    CHECK_INT(work.ang.y, 0xe00);
    work.ang.y = -0xf00;
    CHECK_INT(steer(), TRUE);
    CHECK_INT(work.ang.y, -0xe00);
    work.ang.y = 0x1010;
    CHECK_INT(steer(), TRUE);
    CHECK_INT(work.ang.y, 0x1010);
    work.ang.y = -0x1010;
    CHECK_INT(steer(), TRUE);
    CHECK_INT(work.ang.y, -0x1010);
}

TEST(the_nearest_target_wins_and_a_side_one_only_from_over_it)
{
    setup();
    player_add_target(60.0F, 0.0F, 0.0F, 10.0F);
    player_add_target(30.0F, 0.0F, 0.0F, 10.0F);
    CHECK_INT(steer(), TRUE);
    CHECK_NEAR(motion.accel.x, 25.0F / 14.0F, 0.001F);
    record.target_count = 0;
    player_add_target(30.0F, 0.0F, 0.0F, 10.0F);
    player_add_target(60.0F, 0.0F, 0.0F, 10.0F);
    CHECK_INT(steer(), TRUE);
    CHECK_NEAR(motion.accel.x, 25.0F / 14.0F, 0.001F);
    /* a nearer one behind is passed over */
    player_add_target(-20.0F, 0.0F, 0.0F, 15.0F);
    CHECK_INT(steer(), TRUE);
    /* but over it he takes it, and then it is not ahead of him */
    player_add_target(-10.0F, 0.0F, 0.0F, 15.0F);
    CHECK_INT(steer(), FALSE);
}

#ifdef SA_US
static struct collision_work collision;
static struct collision_shape shapes[2];

TEST(what_is_put_down_too_near_moves_to_the_two_radii)
{
    setup();
    carried_work.pos.x = 3.0F;
    carried_work.pos.y = 100.0F;
    carried_work.pos.z = 4.0F;
    player_put_down_held(&work, &carried_work, &record);
    CHECK_FLOAT(carried_work.pos.x, 3.0F);
    carried_work.collision = &collision;
    collision.shapes = shapes;
    shapes[1].radius = 6.0F;
    record.consts.radius = 4.0F;
    player_put_down_held(&work, &carried_work, &record);
    CHECK_NEAR(carried_work.pos.x, 6.0F, 0.001F);
    CHECK_FLOAT(carried_work.pos.y, 100.0F);
    CHECK_NEAR(carried_work.pos.z, 8.0F, 0.001F);
    carried_work.pos.x = 20.0F;
    player_put_down_held(&work, &carried_work, &record);
    CHECK_FLOAT(carried_work.pos.x, 20.0F);
}

static int voice, stage_act;
static Bool in_event;

void stream_request_voice(int which)
{
    voice = which;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

Bool event_in_control(void)
{
    return in_event;
}

static int idle(int character, int stage, int act, int first, int second)
{
    memset(&work, 0, sizeof work);
    work.vars.b[1] = character;
    stage_act = stage << 8 | act;
    randoms[0] = first;
    randoms[1] = second;
    random_next = 0;
    voice = -1;
    player_idle_voice(&work);
    return voice;
}

TEST(half_the_time_a_voice_is_the_characters_own)
{
    static const struct {
        int character, voice;
    } own[] = {{CHARACTER_SONIC, 390},    {CHARACTER_TAILS, 391},
               {CHARACTER_KNUCKLES, 392}, {CHARACTER_AMY, 393},
               {CHARACTER_E102, 394},     {CHARACTER_BIG, 395}};
    unsigned i;

    for (i = 0; i < sizeof own / sizeof own[0]; i++) {
        CHECK_INT(idle(own[i].character, 26, 0, UNIT / 2 - 1, 0), own[i].voice);
        /* and always where the stage has no list */
        CHECK_INT(idle(own[i].character, 11, 0, RAND_MAX, 0), own[i].voice);
    }
    CHECK_INT(idle(CHARACTER_SONIC, 19, 0, 0, 0), 396);
}

TEST(else_it_is_the_stages_by_the_act)
{
    CHECK_INT(idle(CHARACTER_SONIC, 1, 0, UNIT / 2, 0), 227);
    CHECK_INT(idle(CHARACTER_SONIC, 1, 1, UNIT / 2, 0), 229);
    /* an act past the list takes its last */
    CHECK_INT(idle(CHARACTER_SONIC, 1, 5, UNIT / 2, 0), 229);
    CHECK_INT(idle(CHARACTER_BIG, 1, 1, UNIT / 2, 0), 230);
    CHECK_INT(idle(CHARACTER_BIG, 26, 3, UNIT / 2, 0), 292);
    /* a character the list leaves out has his own */
    CHECK_INT(idle(CHARACTER_TAILS, 1, 0, UNIT / 2, 0), 391);
    CHECK_INT(idle(CHARACTER_SONIC, 42, 0, UNIT / 2, 0), 390);
}

TEST(amy_in_the_third_act_of_32_takes_the_first_list)
{
    CHECK_INT(idle(CHARACTER_AMY, 32, 2, RAND_MAX, 0), 347);
    CHECK_INT(idle(CHARACTER_AMY, 32, 1, RAND_MAX, 0), 342);
    CHECK_INT(idle(CHARACTER_SONIC, 32, 2, RAND_MAX, 0), 339);
}

TEST(a_garden_picks_at_random)
{
    static const int gardens[] = {STAGE_ALIFE_SS, STAGE_ALIFE_EG,
                                  STAGE_ALIFE_MR};
    int i;

    for (i = 0; i < 3; i++) {
        CHECK_INT(idle(CHARACTER_SONIC, gardens[i], 0, RAND_MAX, 0), 348);
        CHECK_INT(idle(CHARACTER_SONIC, gardens[i], 0, RAND_MAX, UNIT / 2),
                  349);
        CHECK_INT(idle(CHARACTER_SONIC, gardens[i], 0, RAND_MAX, RAND_MAX),
                  350);
        CHECK_INT(idle(CHARACTER_BIG, gardens[i], 0, RAND_MAX, RAND_MAX), 367);
    }
}

TEST(only_player_0_out_of_events_speaks)
{
    in_event = TRUE;
    CHECK_INT(idle(CHARACTER_SONIC, 1, 0, 0, 0), -1);
    in_event = FALSE;
    work.vars.b[0] = 1;
    player_idle_voice(&work);
    CHECK_INT(voice, -1);
    work.vars.b[0] = 0;
    player_idle_voice(&work);
    CHECK_INT(voice, 390);
}
#endif
