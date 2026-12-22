/* src/player/npc.c: Tails as player 1, and the title card */
#include <math.h>
#include <stdlib.h>

#include "check.h"
#include "fakes/xmtrx.h"

#include "player/npc.c"

#define ACTION 0x4
#define JUMP 0x2

static NJS_MATRIX stack[4];
static struct task players[2], tasks[4], *killed;
static struct task_work bodies[2], works[4];
static struct task_motion motions[2];
static struct player records[2];
static struct collision_work collisions[2];
static struct collision_shape shapes[2];
static PDS_PERIPHERAL port;
static int made, room, kills, enabled, mode_set, histories, character,
    stage_act;
static Bool in_event, played_100, played_1a, played_d, sonic_over, beach_clear;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, step == tails_step ? TASK_MOTION | TASK_WORK | TASK_FORCE
                                        : TASK_WORK);
    CHECK_INT(level, step == tails_step ? 1 : 0);
    if (made >= room) {
        return NULL;
    }
    tasks[made].work = &works[made];
    tasks[made].step = step;
    return &tasks[made++];
}

void task_kill(struct task *of)
{
    killed = of;
    kills++;
}

struct task *player_get_task(Uint8 player)
{
    return player_tasks[player];
}

#ifdef SA_US
struct task *us_player_task_8c07cfa0(Uint8 player)
{
    return player_tasks[player];
}
#endif

struct player *player_get(Uint8 player)
{
    return player_records[player];
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 1);
    mode_set = mode;
}

static NJS_POINT3 history;

Bool player_set_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(player, 1);
    CHECK_INT(steps, 0);
    history = *pos;
    histories++;
    return TRUE;
}

void pad_enable_player(Uint8 player)
{
    CHECK_INT(player, 1);
    enabled = TRUE;
}

void pad_disable_player(Uint8 player)
{
    CHECK_INT(player, 1);
    enabled = FALSE;
    pad_records[1].on = pad_records[1].press = 0;
}

void npc_disable(void)
{
    npc_disabled = TRUE;
}

int get_character(void)
{
    return character;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

Bool event_in_control(void)
{
    return in_event;
}

Bool event_was_played(int number)
{
    return number == 0x100  ? played_100
           : number == 0x1a ? played_1a
           : number == 0xd  ? played_d
                            : FALSE;
}

Bool event_flag_check(int flag)
{
    return flag == FLAG_CLEAR_SONIC         ? sonic_over
           : flag == FLAG_SONIC_CLEAR_BEACH ? beach_clear
                                            : FALSE;
}

void camera_get_pos(NJS_POINT3 *pos)
{
    pos->x = 7.0F;
    pos->y = 8.0F;
    pos->z = 9.0F;
}

Angle angle_arc_tan2(Float y, Float x)
{
    return (Angle)(atan2f(y, x) * 65536.0F / 6.2831853F);
}

Float vector_magnitude(NJS_VECTOR *v)
{
    return sqrtf((v->x * v->x) + (v->y * v->y) + (v->z * v->z));
}

Float vector_unit(NJS_VECTOR *v, NJS_VECTOR *out)
{
    Float size = vector_magnitude(v);

    out->x = v->x / size;
    out->y = v->y / size;
    out->z = v->z / size;
    return size;
}

Float point_distance(NJS_POINT3 *from, NJS_POINT3 *to)
{
    NJS_VECTOR way = {to->x - from->x, to->y - from->y, to->z - from->z};

    return vector_magnitude(&way);
}

static NJS_POINT3 projected;

void point_project_centered(NJS_POINT3 *pos, NJS_POINT3 *out)
{
    *out = projected;
}

/* Sonic at 100, 20, 0 facing +x, and Tails 40 behind him, on the ground,
 * with the npc's task in mode */
static void setup(int mode)
{
    int i;

    njInitMatrix(stack, 4, 0);
    room = 4;
    made = 0;
    character = CHARACTER_SONIC;
    stage_act = STAGE_ACT(STAGE_WINDY, 0);
    npc_disabled = FALSE;
    for (i = 0; i < 2; i++) {
        players[i].work = &bodies[i];
        players[i].motion = &motions[i];
        motions[i].record = &records[i];
        player_tasks[i] = &players[i];
        player_work[i] = &bodies[i];
        player_motion[i] = &motions[i];
        player_records[i] = &records[i];
        bodies[i].collision = &collisions[i];
        bodies[i].flags = PLAYER_ON_LAND;
    }
    collisions[1].count = 2;
    collisions[1].shapes = shapes;
    PLAYER_VARS(&bodies[1])->character = CHARACTER_TAILS;
    PLAYER_VARS(&bodies[1])->player = 1;
    bodies[0].pos.x = 100.0F;
    bodies[0].pos.y = bodies[1].pos.y = 20.0F;
    bodies[1].pos.x = 60.0F;
    per_info[1] = &port;
    pad_action_buttons = ACTION;
    pad_jump_buttons = JUMP;
    _nj_screen_.w = 640.0F;
    _nj_screen_.h = 480.0F;
    port_view_aspect = 1.0F;
    npc_task = task_create(TASK_WORK, 0, npc_step);
    works[0].mode = mode;
    works[0].submode = STEER_RUN;
}

static void step(void)
{
    pad_records[1].on = pad_records[1].press = 0;
    npc_step(&tasks[0]);
}

TEST(the_npc_starts_with_tails_behind_the_leader)
{
    setup(NPC_START);
    npc_task = NULL;
    made = 0;
    npc_disabled = FALSE;
    bodies[0].ang.y = 0x4000;
    bodies[0].pos.z = 5.0F;
    CHECK_PTR(npc_create(&players[0]), &tasks[0]);
    CHECK_PTR(npc_task, &tasks[0]);
    CHECK(tasks[0].step == npc_step);
    CHECK(tasks[0].destructor == npc_destroy);
    CHECK_INT(PLAYER_VARS(&works[0])->character, CHARACTER_TAILS);
    CHECK_INT(PLAYER_VARS(&works[0])->player, 1);
    CHECK(tasks[1].step == tails_step);
    CHECK_INT(PLAYER_VARS(&works[1])->character, CHARACTER_TAILS);
    CHECK_INT(PLAYER_VARS(&works[1])->player, 1);
    CHECK_NEAR(works[1].pos.x, 100.0F, 0.001F);
    CHECK_FLOAT(works[1].pos.y, 20.0F);
    CHECK_NEAR(works[1].pos.z, -5.0F, 0.001F);
    /* one already running is kept */
    CHECK_PTR(npc_create(&players[0]), &tasks[0]);
    CHECK_INT(made, 2);
    npc_destroy(&tasks[0]);
    CHECK_PTR(npc_task, NULL);
}

TEST(the_npc_is_made_only_where_tails_may_follow)
{
    setup(NPC_START);
    npc_task = NULL;
    made = 0;
    stage_act = STAGE_ACT(STAGE_PRACTICE, 0);
    CHECK_PTR(npc_create(&players[0]), NULL);
    CHECK_INT(made, 0);
    /* Casinopolis doesn't ask, nor a stage 16 past it */
    npc_disabled = TRUE;
    stage_act = STAGE_ACT(STAGE_CASINO, 3);
    CHECK_PTR(npc_create(&players[0]), &tasks[0]);
    CHECK_INT(npc_disabled, FALSE);
    npc_task = NULL;
    made = 0;
    stage_act = STAGE_ACT(STAGE_CASINO + 16, 0);
    CHECK_PTR(npc_create(&players[0]), &tasks[0]);
    npc_task = NULL;
    made = 0;
    room = 0;
    CHECK_PTR(npc_create(&players[0]), NULL);
    CHECK_PTR(npc_task, NULL);
    room = 1;
    CHECK_PTR(npc_create(&players[0]), &tasks[0]);
}

TEST(the_npcs_mode_is_set_from_outside)
{
    setup(NPC_FOLLOW);
    CHECK_INT(npc_follow(), TRUE);
    CHECK_INT(works[0].mode, NPC_START);
    CHECK_INT(npc_wait(), TRUE);
    CHECK_INT(works[0].mode, NPC_WAIT);
    CHECK_INT(mode_set, PLAYER_MODE_HOVER);
    CHECK_INT(enabled, TRUE);
    CHECK_INT(npc_drop_in(), TRUE);
    CHECK_INT(works[0].mode, NPC_DROP_IN);
    CHECK_INT(mode_set, PLAYER_MODE_RESET);
    CHECK_INT(enabled, FALSE);
    npc_kill();
    CHECK_PTR(killed, &tasks[0]);
    CHECK_PTR(npc_task, NULL);
    npc_kill();
    CHECK_INT(kills, 1);
    CHECK_INT(npc_follow(), FALSE);
    CHECK_INT(npc_wait(), FALSE);
    CHECK_INT(npc_drop_in(), FALSE);
    npc_set_disabled(TRUE);
    CHECK_INT(npc_disabled, TRUE);
}

TEST(tails_is_removed_and_brought_back)
{
    setup(NPC_FOLLOW);
    CHECK_INT(npc_remove_tails(), TRUE);
    CHECK_PTR(killed, &players[1]);
    PLAYER_VARS(&bodies[1])->player = 0;
    CHECK_INT(npc_remove_tails(), FALSE);
    PLAYER_VARS(&bodies[1])->player = 1;
    PLAYER_VARS(&bodies[1])->character = CHARACTER_KNUCKLES;
    CHECK_INT(npc_remove_tails(), FALSE);
    player_tasks[1] = NULL;
    CHECK_INT(npc_remove_tails(), FALSE);
    CHECK_INT(kills, 1);
    CHECK_PTR(npc_create_tails(), &tasks[1]);
    CHECK(tasks[1].step == tails_step);
    CHECK_INT(PLAYER_VARS(&works[1])->character, CHARACTER_TAILS);
    CHECK_INT(PLAYER_VARS(&works[1])->player, 1);
    room = 2;
    CHECK_PTR(npc_create_tails(), NULL);
    npc_task = NULL;
    room = 4;
    CHECK_PTR(npc_create_tails(), NULL);
    CHECK_INT(npc_remove_tails(), TRUE);
    CHECK_INT(kills, 1);
}

TEST(following_starts_10_behind_and_never_hurts_sonic)
{
    setup(NPC_START);
    shapes[0].levels = shapes[1].levels = ~0;
    NPC(&works[0])->timer = 9;
    step();
    CHECK_INT(works[0].mode, NPC_FOLLOW);
    CHECK_INT(works[0].submode, STEER_START);
    CHECK_INT(NPC(&works[0])->timer, 0);
    CHECK_FLOAT(bodies[1].pos.x, 90.0F);
    CHECK_FLOAT(history.x, 90.0F);
    CHECK_INT(shapes[0].levels, (typeof(shapes[0].levels))~SHAPE_HURTS_PLAYERS);
    CHECK_INT(shapes[1].levels, (typeof(shapes[0].levels))~SHAPE_HURTS_PLAYERS);
    step();
    CHECK_INT(works[0].submode, STEER_RUN);
    works[0].submode = STEER_START;
    motions[0].record = NULL;
    step();
    CHECK_INT(works[0].submode, STEER_START);
}

TEST(the_npc_needs_both_players)
{
    setup(NPC_FOLLOW);
    player_tasks[0] = NULL;
    player_work[0] = NULL;
    step();
    CHECK_INT(works[0].mode, NPC_START);
    player_tasks[0] = &players[0];
    works[0].mode = NPC_FOLLOW;
    step();
    player_work[0] = &bodies[0];
    player_tasks[1] = NULL;
    step();
    CHECK_INT(works[0].mode, NPC_FOLLOW);
    CHECK_FLOAT(works[0].pos.x, 0.0F);
}

TEST(tails_waits_out_of_sight_for_start)
{
    setup(NPC_WAIT);
    step();
    CHECK_FLOAT(bodies[1].pos.x, 100.0F);
    CHECK_FLOAT(bodies[1].pos.y, 1000020.0F);
    CHECK_FLOAT(history.y, 1000020.0F);
    CHECK_INT(works[0].mode, NPC_WAIT);
    pad_records[1].press = ~PDD_DGT_ST;
    npc_step(&tasks[0]);
    CHECK_INT(works[0].mode, NPC_WAIT);
    pad_records[1].press = PDD_DGT_ST;
    npc_step(&tasks[0]);
    CHECK_INT(works[0].mode, NPC_DROP_IN);
}

TEST(tails_drops_in_from_above_the_camera)
{
    setup(NPC_DROP_IN);
    motions[1].speed.x = motions[1].speed.y = motions[1].speed.z = 1.0F;
    records[1].speed = motions[1].speed;
    step();
    CHECK_FLOAT(bodies[1].pos.x, 7.0F);
    CHECK_FLOAT(bodies[1].pos.y, 58.0F);
    CHECK_FLOAT(history.y, 58.0F);
    CHECK_FLOAT(motions[1].speed.y, 0.0F);
    CHECK_FLOAT(records[1].speed.x, 0.0F);
    CHECK_FLOAT(records[1].speed.y, 0.0F);
    CHECK_FLOAT(records[1].speed.z, 0.0F);
    CHECK_INT(mode_set, PLAYER_MODE_FLY);
    CHECK_INT(pad_records[1].on, JUMP);
    CHECK_INT(pad_records[1].press, JUMP);
    CHECK_INT(works[0].mode, NPC_FOLLOW);
    CHECK_INT(works[0].submode, STEER_FLY);
    works[0].mode = NPC_STOPPED;
    mode_set = 0;
    player_records[1] = NULL;
    step();
    CHECK_INT(mode_set, 0);
    CHECK_INT(works[0].mode, NPC_STOPPED);
    CHECK_INT(pad_records[1].press, JUMP);
}

TEST(tails_hides_where_he_may_not_follow)
{
    setup(NPC_FOLLOW);
    stage_act = STAGE_ACT(STAGE_PRACTICE, 0);
    step();
    CHECK_INT(works[0].mode, NPC_HIDDEN);
    CHECK_INT(mode_set, PLAYER_MODE_STILL);
    CHECK_INT(enabled, TRUE);
    CHECK_FLOAT(bodies[1].pos.y, 1000020.0F);
    stage_act = STAGE_ACT(STAGE_WINDY, 0);
    step();
    CHECK_INT(works[0].mode, NPC_START);
}

TEST(tails_leaves_after_four_steps)
{
    int i;

    setup(NPC_LEAVE);
    for (i = 0; i < 4; i++) {
        step();
        CHECK_INT(works[0].mode, NPC_LEAVE);
    }
    step();
    CHECK_INT(works[0].mode, NPC_GONE);
    CHECK_INT(mode_set, PLAYER_MODE_STILL);
    CHECK_FLOAT(bodies[1].pos.y, 1000020.0F);
    step();
    CHECK_INT(works[0].mode, NPC_DROP_IN);
    CHECK_INT(mode_set, PLAYER_MODE_RESET);
}

TEST(port_b_takes_tails_until_it_rests_300_steps)
{
    int i;

    setup(NPC_FOLLOW);
    port.on = PDD_DGT_ST;
    step();
    CHECK_INT(works[0].mode, NPC_FOLLOW);
    port.on = PDD_DGT_TA;
    step();
    CHECK_INT(works[0].mode, NPC_PAD);
    CHECK_INT(enabled, TRUE);
    NPC(&works[0])->timer = 5;
    step();
    CHECK_INT(NPC(&works[0])->timer, 0);
    port.on = PDD_DGT_ST;
    NPC(&works[0])->timer = 5;
    step();
    CHECK_INT(NPC(&works[0])->timer, 0);
    port.on = 0;
    port.y1 = -1;
    NPC(&works[0])->timer = 5;
    step();
    CHECK_INT(NPC(&works[0])->timer, 0);
    port.y1 = 0;
    for (i = 0; i < 300; i++) {
        step();
        CHECK_INT(works[0].mode, NPC_PAD);
    }
    step();
    CHECK_INT(works[0].mode, NPC_FOLLOW);
    CHECK_INT(enabled, FALSE);
    port.x1 = 1;
    step();
    CHECK_INT(works[0].mode, NPC_PAD);
    /* lost, he drops in again */
    bodies[1].pos.x = -1000.0F;
    step();
    CHECK_INT(works[0].mode, NPC_DROP_IN);
}

TEST(tails_is_lost_far_off_or_300_steps_out_of_view)
{
    int i;

    setup(NPC_FOLLOW);
    bodies[1].pos.x = -901.0F;
    NPC(&works[0])->unseen = 7;
    step();
    CHECK_INT(works[0].mode, NPC_DROP_IN);
    CHECK_INT(NPC(&works[0])->unseen, 0);
    bodies[1].pos.x = -899.0F;
    works[0].mode = NPC_FOLLOW;
    projected.x = 321.0F;
    for (i = 0; i < 301; i++) {
        step();
        CHECK_INT(works[0].mode, NPC_FOLLOW);
        CHECK_INT(NPC(&works[0])->unseen, i + 1);
    }
    step();
    CHECK_INT(works[0].mode, NPC_DROP_IN);
    CHECK_INT(NPC(&works[0])->unseen, 0);
}

static int unseen(Float x, Float y, Float z)
{
    projected.x = x;
    projected.y = y;
    projected.z = z;
    NPC(&works[0])->unseen = 5;
    CHECK_INT(npc_watch(&tasks[0], &bodies[0], &bodies[1]), NPC_NOT_LOST);
    return NPC(&works[0])->unseen;
}

TEST(the_view_is_the_screen)
{
    setup(NPC_FOLLOW);
    bodies[1].pos.x = 50.0F;
    CHECK_INT(unseen(320.0F, 240.0F, -50.0F), 0);
    CHECK_INT(unseen(-320.0F, -240.0F, 0.0F), 0);
    CHECK_INT(unseen(320.5F, 0.0F, 0.0F), 6);
    CHECK_INT(unseen(-320.5F, 0.0F, 0.0F), 6);
    CHECK_INT(unseen(0.0F, 240.5F, 0.0F), 6);
    CHECK_INT(unseen(0.0F, -240.5F, 0.0F), 6);
    CHECK_INT(unseen(0.0F, 0.0F, -50.5F), 6);
    /* a wider window sees more */
    port_view_aspect = 0.75F;
    CHECK_INT(unseen(426.0F, 0.0F, 0.0F), 0);
    CHECK_INT(unseen(427.0F, 0.0F, 0.0F), 6);
    /* near, he is never unseen */
    bodies[1].pos.x = 51.0F;
    CHECK_INT(unseen(999.0F, 0.0F, 0.0F), 0);
}

/* steer with Tails to be gap from his aim, which is 5 short of Sonic */
static Float stroke(int submode, Float gap)
{
    bodies[1].pos.x = 95.0F - gap;
    works[0].submode = submode;
    step();
    return pad_sticks[1].stroke;
}

TEST(tails_runs_after_him_by_the_distance)
{
    setup(NPC_FOLLOW);
    CHECK_FLOAT(stroke(STEER_RUN, 41.0F), 1.0F);
    CHECK_NEAR(pad_sticks[1].ang, 0, 1);
    CHECK_NEAR(stroke(STEER_RUN, 30.0F), 0.75F, 0.0001F);
    CHECK_NEAR(stroke(STEER_RUN, 16.0F), 0.4F, 0.0001F);
    CHECK_FLOAT(stroke(STEER_RUN, 14.0F), 0.005F);
    CHECK_FLOAT(stroke(STEER_RUN, 0.9F), 0.0F);
    records[1].speed.x = 1.0F;
    records[1].consts.running_speed = 2.0F;
    CHECK_FLOAT(stroke(STEER_RUN, 14.0F), 0.0F);
    /* running up to a slow Sonic, he brakes */
    records[1].speed.x = 3.0F;
    records[0].consts.trot_speed = 0.5F;
    motions[1].speed.x = 2.0F;
    CHECK_FLOAT(stroke(STEER_RUN, 14.0F), 1.0F);
    CHECK_NEAR(pad_sticks[1].ang, 0x8000, 1);
    records[0].speed.x = 0.5F;
    CHECK_FLOAT(stroke(STEER_RUN, 14.0F), 0.0F);
    CHECK_FLOAT(works[0].pos.x, 81.0F);
    CHECK_INT(works[0].submode, STEER_RUN);
}

TEST(tails_aims_at_his_own_side_of_him)
{
    setup(NPC_FOLLOW);
    bodies[1].pos.x = 100.0F;
    bodies[1].pos.z = 25.0F;
    bodies[1].ang.y = 0x123;
    step();
    CHECK_NEAR(pad_sticks[1].stroke, 0.5F, 0.0001F);
    CHECK_NEAR(pad_sticks[1].ang, -0x4000, 1);
    CHECK_INT(works[0].ang.y, 0x123);
}

TEST(tails_jumps_after_a_slow_sonic_20_above)
{
    setup(NPC_FOLLOW);
    records[0].consts.running_speed = 2.0F;
    bodies[0].pos.y = 40.0F;
    step();
    CHECK_INT(works[0].submode, STEER_RUN);
    bodies[0].pos.y = 40.5F;
    records[0].speed.x = 2.0F;
    step();
    CHECK_INT(works[0].submode, STEER_RUN);
    records[0].speed.x = 1.9F;
    bodies[1].flags = 0;
    step();
    CHECK_INT(works[0].submode, STEER_RUN);
    bodies[1].flags = PLAYER_ON_TASK;
    step();
    CHECK_INT(works[0].submode, STEER_JUMP);
    CHECK_INT(pad_records[1].press, JUMP);
}

TEST(a_jump_turns_into_flight_as_it_falls)
{
    setup(NPC_FOLLOW);
    bodies[1].flags = 0;
    motions[1].speed.y = 1.0F;
    CHECK_NEAR(stroke(STEER_JUMP, 10.0F), 0.5F, 0.0001F);
    CHECK_INT(pad_records[1].on, JUMP);
    CHECK_INT(works[0].submode, STEER_JUMP);
    CHECK_FLOAT(stroke(STEER_JUMP, 30.0F), 1.0F);
    CHECK_FLOAT(stroke(STEER_JUMP, 1.9F), 0.0F);
    bodies[1].pos.y = 23.0F;
    stroke(STEER_JUMP, 10.0F);
    CHECK_INT(pad_records[1].on, 0);
    bodies[1].pos.y = 22.9F;
    motions[1].speed.y = -0.1F;
    stroke(STEER_JUMP, 10.0F);
    CHECK_INT(works[0].submode, STEER_FLY);
    CHECK_INT(pad_records[1].press, JUMP);
    /* landing, once he uncurls */
    motions[1].speed.y = 0.0F;
    bodies[1].flags = PLAYER_ON_LAND | PLAYER_BALL;
    stroke(STEER_JUMP, 10.0F);
    CHECK_INT(works[0].submode, STEER_JUMP);
    bodies[1].flags = PLAYER_ON_LAND;
    stroke(STEER_JUMP, 10.0F);
    CHECK_INT(works[0].submode, STEER_RUN);
}

TEST(flying_he_comes_down_over_sonic)
{
    setup(NPC_FOLLOW);
    bodies[1].flags = 0;
    CHECK_FLOAT(stroke(STEER_FLY, 30.0F), 1.0F);
    CHECK_INT(pad_records[1].on, JUMP);
    CHECK_NEAR(stroke(STEER_FLY, 10.0F), 0.5F, 0.0001F);
    CHECK_INT(pad_records[1].on, JUMP);
    bodies[1].pos.y = 21.0F;
    CHECK_FLOAT(stroke(STEER_FLY, 1.0F), 0.0F);
    CHECK_INT(pad_records[1].on, 0);
    CHECK_INT(pad_records[1].press, ACTION);
    stroke(STEER_FLY, 20.0F);
    CHECK_INT(pad_records[1].press, 0);
    CHECK_INT(works[0].submode, STEER_FLY);
    bodies[1].flags = PLAYER_ON_LAND;
    stroke(STEER_FLY, 20.0F);
    CHECK_INT(works[0].submode, STEER_RUN);
}

TEST(descending_he_flies_again_20_above_sonic)
{
    setup(NPC_FOLLOW);
    bodies[1].flags = 0;
    bodies[1].pos.y = 40.0F;
    CHECK_NEAR(stroke(STEER_DESCEND, 10.0F), 0.5F, 0.0001F);
    CHECK_FLOAT(stroke(STEER_DESCEND, 40.0F), 1.0F);
    CHECK_FLOAT(stroke(STEER_DESCEND, 1.0F), 0.0F);
    CHECK_INT(works[0].submode, STEER_DESCEND);
    CHECK_INT(pad_records[1].on, 0);
    bodies[1].pos.y = 39.0F;
    stroke(STEER_DESCEND, 10.0F);
    CHECK_INT(works[0].submode, STEER_FLY);
    CHECK_INT(pad_records[1].on, JUMP);
    CHECK_INT(pad_records[1].press, JUMP);
    bodies[1].flags = PLAYER_ON_LAND;
    stroke(STEER_DESCEND, 10.0F);
    CHECK_INT(works[0].submode, STEER_RUN);
}

TEST(catching_up_he_moves_a_unit_a_step)
{
    setup(NPC_FOLLOW);
    CHECK_FLOAT(stroke(STEER_CATCH_UP, 95.0F), 0.0F);
    CHECK_FLOAT(bodies[1].pos.x, 1.0F);
    CHECK_INT(works[0].submode, STEER_CATCH_UP);
    bodies[1].flags = PLAYER_HURT;
    stroke(STEER_CATCH_UP, 95.0F);
    CHECK_INT(works[0].submode, STEER_RUN);
    CHECK_INT(pad_records[1].on, ACTION);
    bodies[1].flags = 0;
    stroke(STEER_CATCH_UP, 44.0F);
    CHECK_INT(works[0].submode, STEER_RUN);
}

TEST(stuck_60_steps_he_jumps)
{
    int i;

    setup(NPC_FOLLOW);
    stroke(STEER_RUN, 35.0F);
    CHECK_INT(NPC(&works[0])->still, 0);
    for (i = 0; i < 60; i++) {
        step();
        CHECK_INT(works[0].submode, STEER_RUN);
    }
    step();
    CHECK_INT(works[0].submode, STEER_JUMP);
    CHECK_INT(pad_records[1].press, JUMP);
    CHECK_INT(NPC(&works[0])->still, 0);
    /* but not near Sonic */
    stroke(STEER_RUN, 30.0F);
    for (i = 0; i < 70; i++) {
        step();
    }
    CHECK_INT(works[0].submode, STEER_RUN);
    CHECK_INT(NPC(&works[0])->still, 70);
}

TEST(an_angle_to_a_point_gives_both_distances)
{
    NJS_POINT3 from = {1.0F, 2.0F, 3.0F}, to = {1.0F, 14.0F, 8.0F};
    Float distance, across;

    CHECK_NEAR(npc_angle_to(&from, &to, &distance, &across), 0x4000, 1);
    CHECK_FLOAT(distance, 13.0F);
    CHECK_FLOAT(across, 5.0F);
    CHECK_NEAR(npc_angle_to(&to, &from, NULL, NULL), -0x4000, 1);
}

TEST(the_stick_brakes_against_the_speed)
{
    NJS_VECTOR speed = {0.0F, 9.0F, 0.0F};
    Float push = 5.0F;
    Angle ang = 5;

    npc_stick_against(&speed, &push, &ang);
    CHECK_FLOAT(push, 0.0F);
    CHECK_INT(ang, 0);
    speed.z = 1.0F;
    npc_stick_against(&speed, &push, &ang);
    CHECK_FLOAT(push, 1.0F);
    CHECK_NEAR(ang, 0xc000, 1);
    npc_stick_against(&speed, NULL, NULL);
    speed.z = 0.0F;
    npc_stick_against(&speed, NULL, NULL);
}

TEST(two_guards_that_touch_clash)
{
    setup(NPC_FOLLOW);
    collisions[0].owner = &players[0];
    collisions[1].owner = &players[1];
    collisions[0].hit = &collisions[1];
    collisions[1].hit = &collisions[0];
    CHECK_INT(npc_players_clash(&players[0], &players[1]), FALSE);
    bodies[0].flags = PLAYER_GUARD | COLLISION_TOUCHING;
    CHECK_INT(npc_players_clash(&players[0], &players[1]), FALSE);
    CHECK_INT(npc_players_clash(&players[1], &players[0]), FALSE);
    bodies[1].flags = PLAYER_GUARD;
    CHECK_INT(npc_players_clash(&players[0], &players[1]), TRUE);
    CHECK_INT(npc_players_clash(&players[1], &players[0]), TRUE);
    collisions[0].hit = &collisions[0];
    CHECK_INT(npc_players_clash(&players[0], &players[1]), FALSE);
    CHECK_INT(npc_players_clash(&players[1], &players[0]), FALSE);
}

static Bool may(int stage, int act)
{
    npc_disabled = FALSE;
    stage_act = STAGE_ACT(stage, act);
    return npc_permit();
}

TEST(tails_may_follow_by_stage_and_act)
{
    /* bit act of each: with the story against him, then for him */
    static const struct {
        int stage, never, story;
    } stages[] = {
        {STAGE_PRACTICE, 0, 0},     {STAGE_BEACH, 0, 0xf},
        {STAGE_WINDY, 0xf, 0xf},    {STAGE_CASINO, 0x3, 0x3},
        {STAGE_ICECAP, 0x3, 0x3},   {STAGE_TWINKLE, 0, 0x3},
        {STAGE_HIGHWAY, 0, 0x5},    {STAGE_MOUNTAIN, 0, 0x3},
        {STAGE_SKY_DECK, 0xf, 0xf}, {STAGE_RUIN, 0, 0x3},
        {STAGE_FINAL, 0, 0xf},      {STAGE_SHELTER, 0, 0},
        {STAGE_MYSTIC_RUINS, 0, 0},
    };
    unsigned i;
    int act;

    setup(NPC_FOLLOW);
    for (i = 0; i < sizeof stages / sizeof stages[0]; i++) {
        for (act = 0; act < 4; act++) {
            sonic_over = FALSE;
            CHECK_INT(may(stages[i].stage, act), stages[i].never >> act & 1);
            sonic_over = TRUE;
            CHECK_INT(may(stages[i].stage, act), stages[i].story >> act & 1);
            /* Twinkle Park's first act lets him in once */
            CHECK_INT(npc_disabled,
                      stages[i].stage == STAGE_TWINKLE && act == 0);
        }
    }
    character = CHARACTER_TAILS;
    CHECK_INT(may(STAGE_WINDY, 0), FALSE);
    character = CHARACTER_SONIC;
    in_event = TRUE;
    CHECK_INT(may(STAGE_WINDY, 0), FALSE);
    in_event = FALSE;
    npc_disabled = TRUE;
    CHECK_INT(npc_permit(), FALSE);
}

TEST(the_story_lets_tails_follow_between_events)
{
    CHECK_INT(npc_story_allows(), FALSE);
    played_100 = TRUE;
    CHECK_INT(npc_story_allows(), TRUE);
    played_1a = TRUE;
    CHECK_INT(npc_story_allows(), FALSE);
    beach_clear = TRUE;
    CHECK_INT(npc_story_allows(), TRUE);
    played_d = TRUE;
    CHECK_INT(npc_story_allows(), FALSE);
    menu_state.mode = MENU_MODE_TRIAL;
    CHECK_INT(npc_story_allows(), TRUE);
}

/* the title card */
static NJS_TEXNAME names[1];
static char *loaded;
static int load_result, quads, releases;
static Float quad_x;

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    CHECK_PTR(texlist, &title_card_texlist);
    loaded = texlist->textures->filename;
    return load_result;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    CHECK_PTR(texlist, &title_card_texlist);
    releases++;
    return 0;
}

void screen_quad_draw(int texture, Float x, Float y, Float z)
{
    CHECK_INT(texture, QUAD_CENTERED);
    CHECK_FLOAT(y, SCREEN_MIDDLE_Y);
    CHECK_FLOAT(z, 1000.0F);
    quad_x = x;
    quads++;
}

static int fogs;

void njFogDisable(void)
{
    fogs++;
}

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    CHECK_INT(col1, 0xff000000);
    CHECK_INT(col2, 0xff000000);
    CHECK_INT(col3, 0xff000000);
}

static const char *card(int stage, int who)
{
    title_card_texlist.textures = names;
    loaded = NULL;
    character = who;
    stage_act = STAGE_ACT(stage, 1);
    if (title_card_begin(0) != 0) {
        return "none";
    }
    return loaded;
}

TEST(each_story_stage_has_its_characters_card)
{
    CHECK_STR(card(STAGE_BEACH, CHARACTER_SONIC), "s_stage01");
    CHECK_STR(card(STAGE_FINAL, CHARACTER_SONIC), "s_stage10");
    CHECK_STR(card(STAGE_HIGHWAY, CHARACTER_TAILS), "m_stage05");
    CHECK_STR(card(STAGE_CASINO, CHARACTER_KNUCKLES), "k_stage02");
    CHECK_STR(card(STAGE_SHELTER, CHARACTER_AMY), "a_stage02");
    CHECK_STR(card(STAGE_BEACH, CHARACTER_BIG), "b_stage03");
    CHECK_STR(card(STAGE_FINAL, CHARACTER_E102), "e_stage01");
    /* a stage he doesn't play, and those with no story */
    CHECK_STR(card(STAGE_SHELTER, CHARACTER_SONIC), "none");
    CHECK_STR(card(STAGE_BEACH, CHARACTER_EGGMAN), "none");
    CHECK_STR(card(STAGE_BEACH, CHARACTER_TIKAL), "none");
}

TEST(fields_and_other_stages_have_their_own_cards)
{
    CHECK_STR(card(STAGE_STATION_SQUARE, 0), "t_stationsquare");
    CHECK_STR(card(STAGE_EGG_CARRIER_INSIDE, 0), "t_eggcarrier");
    CHECK_STR(card(STAGE_PAST, 0), "t_misticruin");
    CHECK_STR(card(STAGE_PRACTICE, 0), "st_stage05");
    CHECK_STR(card(STAGE_CART, 0), "st_stage03");
    CHECK_STR(card(STAGE_SUNABOARD, 0), "st_stage04");
    CHECK_STR(card(STAGE_CHAOS0, 0), "none");
    CHECK_STR(card(STAGE_ALIFE_SS, 0), "none");
    load_result = -1;
    CHECK_STR(card(STAGE_CART, 0), "none");
    CHECK_STR(loaded, "st_stage03");
}

#ifdef SA_US
TEST(the_us_release_has_english_cards)
{
    us_language_8c754bfc = 1;
    CHECK_STR(card(STAGE_BEACH, CHARACTER_SONIC), "s_stage01_e");
    CHECK_STR(card(STAGE_BEACH, CHARACTER_E102), "e_stage02_e");
    CHECK_STR(card(STAGE_PAST, 0), "t_misticruin_e");
    CHECK_STR(card(STAGE_PRACTICE, 0), "st_stage05_e");
    CHECK_STR(card(STAGE_SHOOTING1, 0), "st_stage01_e");
}
#endif

TEST(a_card_shows_its_frames_and_waits_for_a_save)
{
    int i;

    draw_off = TRUE;
    card(STAGE_BEACH, CHARACTER_SONIC);
    CHECK_INT(draw_off, FALSE);
    CHECK_INT(title_card.frames, 180);
    title_card_begin(3);
    for (i = 0; i < 4; i++) {
        CHECK_INT(title_card_step(), FALSE);
    }
    CHECK_FLOAT(quad_x, SCREEN_MIDDLE_X + 32.0F);
    card_saving = 1;
    CHECK_INT(title_card_step(), FALSE);
    CHECK_INT(releases, 0);
    CHECK_INT(draw_off, FALSE);
    card_saving = 0;
    CHECK_INT(title_card_step(), TRUE);
    CHECK_INT(releases, 1);
    CHECK_INT(draw_off, TRUE);
    CHECK_INT(quads, 6);
    card(STAGE_PAST, 0);
    title_card_step();
    CHECK_FLOAT(quad_x, SCREEN_MIDDLE_X);
    card(STAGE_CART, 0);
    title_card_step();
    CHECK_FLOAT(quad_x, SCREEN_MIDDLE_X + 8.0F);
}
