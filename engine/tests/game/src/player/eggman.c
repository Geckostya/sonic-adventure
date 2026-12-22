/* src/player/eggman.c: Eggman on foot, and the edit mode */
#include <stdlib.h>

#include "check.h"
#include "fakes/xmtrx.h"

#include "player/eggman.c"

/* what the last step called, one letter each, in order: t turn to stick,
 * g/r/b/a/l/p accelerate on the ground, rolling, braking, in the air,
 * launched, on a path, A/P/U apply plainly, on a path, pushing, c collide,
 * s take speed, m move on a path, u turn upright, T steer to a target,
 * e event paths */
static char calls[32];

static NJS_MATRIX stack[8];
static struct task task, floor_task;
static struct task_work work;
static struct task_motion motion;
static struct player record;
static struct event_work event;
static struct collision_work collision, other_shapes;
static struct collision_shape shape, other_shape;
static struct task_force force;
static struct task_work camera_body;
static Bool stick, stick_back, jump, hold, target;
static int hit, facing, into, loaded, released, freed, bursts, sounds, placed;
static Angle heading;
static NJS_VECTOR carried;

static int note(char c)
{
    int at = strlen(calls);

    CHECK(at < 31);
    calls[at] = c;
    calls[at + 1] = 0;
    return 0;
}

#define MOVER(name, letter)                                                    \
    void name(struct task_work *w, struct task_motion *m, struct player *p)    \
    {                                                                          \
        CHECK(w == &work && m == &motion && p == &record);                     \
        note(letter);                                                          \
    }

MOVER(player_turn_to_stick, 't')
MOVER(player_accel_ground, 'g')
MOVER(player_accel_roll, 'r')
MOVER(player_accel_brake, 'b')
MOVER(player_accel_air, 'a')
MOVER(player_accel_launched, 'l')
MOVER(player_accel_path, 'p')
MOVER(player_apply_accel, 'A')
MOVER(player_apply_path_accel, 'P')
MOVER(player_apply_push, 'U')
MOVER(player_take_speed, 's')
MOVER(player_move_on_path, 'm')
MOVER(player_turn_upright, 'u')

int player_collide(struct task_work *w, struct task_motion *m, struct player *p)
{
    note('c');
    return hit;
}

Bool player_steer_to_target(struct task_work *w, struct task_motion *m,
                            struct player *p)
{
    note('T');
    return target;
}

void event_paths_step(struct task_work *w)
{
    note('e');
}

Bool player_read_stick(struct task_work *w, Angle *ang, Float *stroke)
{
    return stick;
}

Bool player_stick_back_or_end_event(struct task_work *w, struct task_motion *m)
{
    return stick_back;
}

int player_face_wall(struct task_work *w, struct task_motion *m)
{
    return facing;
}

int player_stick_into_wall(struct task_work *w, struct task_motion *m)
{
    return into;
}

enum player_jump player_jump_pressed(struct task_work *w, struct player *p)
{
    return jump;
}

Bool player_count_jump_hold(struct task_work *w, struct player *p)
{
    return hold;
}

void player_set_accel(Sint8 player, Float x, Float y, Float z)
{
    carried.x = x;
    carried.y = y;
    carried.z = z;
}

void player_set_heading(Sint8 player, Angle ang)
{
    heading = ang;
}

void player_crash_burst(struct task_work *w)
{
    bursts++;
}

void player_init(int player, struct task *of)
{
    of->motion->record = &record;
    record.consts.radius = 3.5F;
}

void player_free(int player)
{
    freed = player + 1;
}

void collision_init(struct task *of, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_PTR(shapes, eggman_shapes);
    CHECK_INT(kind, COLLISION_PLAYER);
    CHECK_INT(count, 1);
    of->work->collision = &collision;
}

void texture_load_character(int character)
{
    CHECK_INT(character, CHARACTER_EGGMAN);
    loaded++;
}

void texture_release_character(int character)
{
    CHECK_INT(character, CHARACTER_EGGMAN);
    released++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, SE_JUMP);
    return ++sounds;
}

void stage_place_player(struct task_work *w)
{
    placed++;
}

static NJS_ACTION *drawn;
static NJS_OBJECT *tree;
static Float drawn_frame;
static NJS_MATRIX at;

void draw_action(NJS_ACTION *action, Float frame)
{
    drawn = action;
    drawn_frame = frame;
    njGetMatrix(&at);
}

void draw_tree(NJS_OBJECT *object)
{
    tree = object;
    drawn_frame = -1.0F;
}

/* Eggman standing in mode */
static void setup(int mode)
{
    njInitMatrix(stack, 8, 0);
    task.work = &work;
    task.motion = &motion;
    motion.record = &record;
    work.event = &event;
    work.collision = &collision;
    work.mode = mode;
    work.flags = PLAYER_ON_LAND;
    collision.shapes = &shape;
    collision.owner = &task;
    collision.hit = &other_shapes;
    other_shapes.shapes = &other_shape;
    record.anim.actions = eggman_actions;
    record.anim.state = PLAYER_ANIM_LOOP;
    record.consts.trot_speed = 1.0F;
    record.consts.running_speed = 2.0F;
    record.consts.sprint_speed = 3.0F;
    record.consts.full_speed = 4.0F;
    record.consts.launch_speed = 1.5F;
    record.consts.jump_speed = 1.6F;
    record.consts.jump_hold_speed = 0.1F;
    record.consts.height = 10.0F;
    camera_work = &camera_body;
}

static const char *step(void)
{
    calls[0] = 0;
    eggman_step(&task);
    return calls;
}

/* step from mode, and check the mode and action it ends in */
#define GOES(from, to, does)                                                   \
    do {                                                                       \
        work.mode = (from);                                                    \
        step();                                                                \
        CHECK_INT(work.mode, (to));                                            \
        CHECK_INT(record.anim.action, (does));                                 \
    } while (0)

TEST(he_starts_with_his_actions_shape_and_textures)
{
    setup(EGGMAN_INIT);
    motion.record = NULL;
    work.collision = &collision;
    record.anim.actions = NULL;
    CHECK_STR(step(), "");
    CHECK_INT(PLAYER_VARS(&work)->character, CHARACTER_EGGMAN);
    CHECK_PTR(record.anim.actions, eggman_actions);
    CHECK_PTR(record.anim.welds, eggman_welds);
    CHECK_INT(record.anim.action, ACTION_STAND);
    CHECK_FLOAT(shape.radius, 3.5F);
    CHECK_INT(work.mode, EGGMAN_STAND);
    CHECK_INT(loaded, 1);
    CHECK_INT(stub_calls("collision_register"), 1);
    CHECK_INT(stub_calls("player_finish_step"), 1);
    CHECK_INT(stub_calls("shadow_update"), 1);
    CHECK_INT(stub_calls("player_anim_step"), 1);
    PLAYER_VARS(&work)->player = 1;
    task.destructor(&task);
    CHECK_INT(freed, 2);
    CHECK_INT(released, 1);
}

TEST(each_mode_moves_him_its_own_way)
{
    static const struct {
        int mode;
        const char *calls;
    } modes[] = {
        {EGGMAN_STAND, "tgAcs"},   {EGGMAN_PATH, "pPm"},
        {EGGMAN_PATH_SPIN, "rPm"}, {EGGMAN_PUSH, "gUcs"},
        {EGGMAN_BACK, "bAcs"},     {EGGMAN_POSE, ""},
        {EGGMAN_DOWN, "urAcs"},    {EGGMAN_EDIT, ""},
    };
    unsigned i;

    setup(0);
    for (i = 0; i < sizeof modes / sizeof modes[0]; i++) {
        record.speed.x = modes[i].mode == EGGMAN_STAND  ? 0.0F
                         : modes[i].mode == EGGMAN_BACK ? -2.0F
                                                        : 2.0F;
        into = PLAYER_WALL_HEAD_ON;
        work.mode = modes[i].mode;
        CHECK_STR(step(), modes[i].calls);
        CHECK_INT(work.mode, modes[i].mode);
    }
    work.mode = EGGMAN_HURT;
    TASK_TIMER(&work) = PLAYER_HURT_STEPS + 1;
    CHECK_STR(step(), "ugAcs");
    CHECK_INT(work.mode, EGGMAN_HURT);
    record.anim.action = ACTION_CRASH;
    work.mode = EGGMAN_CRASH;
    CHECK_STR(step(), "bAcs");
    record.anim.action = ACTION_SKID;
    record.speed.x = 1.0F;
    stick_back = TRUE;
    work.mode = EGGMAN_STOP;
    CHECK_STR(step(), "bAcs");
    CHECK_INT(work.mode, EGGMAN_STOP);
}

TEST(in_the_air_he_steers_to_a_target_or_by_the_stick)
{
    setup(EGGMAN_JUMP);
    work.flags = 0;
    motion.speed.y = 1.0F;
    CHECK_STR(step(), "uTaAcs");
    work.mode = EGGMAN_FALL;
    CHECK_STR(step(), "uTaAcs");
    target = TRUE;
    CHECK_STR(step(), "uTAcs");
    work.mode = EGGMAN_JUMP;
    CHECK_STR(step(), "uTAcs");
    work.mode = EGGMAN_SPRING;
    CHECK_STR(step(), "aAcs");
    work.mode = EGGMAN_LAUNCH;
    record.speed.y = 1.5F;
    CHECK_STR(step(), "lAcs");
    record.speed.y = 1.4F;
    CHECK_STR(step(), "aAcs");
    CHECK_INT(work.mode, EGGMAN_LAUNCH);
}

TEST(standing_he_walks_by_the_stick_or_a_push)
{
    setup(EGGMAN_STAND);
    GOES(EGGMAN_STAND, EGGMAN_STAND, ACTION_STAND);
    stick = TRUE;
    GOES(EGGMAN_STAND, EGGMAN_WALK, ACTION_WALK);
    CHECK_STR(calls, "gAcs");
    stick = FALSE;
    record.speed.x = -0.1F;
    GOES(EGGMAN_STAND, EGGMAN_WALK, ACTION_WALK);
    record.speed.x = 0.0F;
    GOES(EGGMAN_WALK, EGGMAN_STAND, ACTION_STAND);
}

TEST(his_walk_quickens_with_his_speed)
{
    static const struct {
        Float speed;
        int action;
    } paces[] = {
        {1.0F, ACTION_WALK},   {1.1F, ACTION_TROT},       {2.0F, ACTION_TROT},
        {2.1F, ACTION_RUN},    {3.0F, ACTION_RUN},        {3.1F, ACTION_SPRINT},
        {4.0F, ACTION_SPRINT}, {4.1F, ACTION_FULL_SPEED},
    };
    unsigned i;

    setup(EGGMAN_WALK);
    for (i = 0; i < sizeof paces / sizeof paces[0]; i++) {
        record.speed.x = paces[i].speed;
        GOES(EGGMAN_WALK, EGGMAN_WALK, paces[i].action);
        CHECK_FLOAT(record.action_speed, paces[i].speed);
    }
    /* slipping plays it faster */
    record.speed.x = 0.5F;
    motion.slip = 0.2F;
    GOES(EGGMAN_WALK, EGGMAN_WALK, ACTION_TROT);
    CHECK_FLOAT(record.action_speed, 4.5F);
}

TEST(turned_round_he_sets_off_at_a_trot)
{
    setup(EGGMAN_WALK);
    record.speed.x = 0.5F;
    record.anim.previous = ACTION_TURN;
    record.anim.current = ACTION_WALK;
    step();
    CHECK_FLOAT(record.speed.x, 1.5F);
    record.anim.current = ACTION_TURN;
    step();
    CHECK_FLOAT(record.speed.x, 1.5F);
}

TEST(a_wall_at_speed_throws_him_back)
{
    setup(EGGMAN_WALK);
    record.speed.x = 2.0F;
    record.speed.z = -1.0F;
    hit = 1;
    GOES(EGGMAN_WALK, EGGMAN_WALK, ACTION_TROT);
    hit = PLAYER_CRASHED;
    GOES(EGGMAN_WALK, EGGMAN_CRASH, ACTION_CRASH);
    CHECK_STR(calls, "gAc");
    CHECK_FLOAT(record.speed.x, -2.0F);
    CHECK_FLOAT(record.speed.z, 1.0F);
    CHECK_INT(bursts, 1);
    GOES(EGGMAN_CRASH, EGGMAN_CRASH, ACTION_CRASH);
    record.anim.action = ACTION_CRASH_LAND;
    GOES(EGGMAN_CRASH, EGGMAN_CRASH, ACTION_CRASH_LAND);
    record.anim.action = ACTION_STAND;
    GOES(EGGMAN_CRASH, EGGMAN_STAND, ACTION_STAND);
    work.flags = 0;
    GOES(EGGMAN_CRASH, EGGMAN_FALL, ACTION_FALL);
}

TEST(he_jumps_from_the_ground_with_what_carries_him)
{
    setup(EGGMAN_STAND);
    jump = TRUE;
    work.flags = PLAYER_ON_LAND | PLAYER_ON_TASK;
    record.jump_steps = 7;
    GOES(EGGMAN_STAND, EGGMAN_JUMP, ACTION_JUMP);
    CHECK_FLOAT(record.speed.y, 1.6F);
    CHECK_FLOAT(record.action_speed, 2.0F);
    CHECK_INT(work.flags & (PLAYER_ON_TASK | PLAYER_ATTACKING),
              PLAYER_ATTACKING);
    CHECK_INT(record.jump_steps, 0);
    CHECK_INT(sounds, 1);
    CHECK_INT(stub_calls("player_set_accel"), -1);
    record.ground_task = &floor_task;
    work.flags = PLAYER_ON_LAND;
    GOES(EGGMAN_WALK, EGGMAN_JUMP, ACTION_JUMP);
    CHECK_FLOAT(carried.x, 0.0F);
    floor_task.force = &force;
    force.speed.x = 1.0F;
    force.speed.y = 2.0F;
    force.speed.z = 3.0F;
    GOES(EGGMAN_STOP, EGGMAN_JUMP, ACTION_JUMP);
    CHECK_FLOAT(carried.x, 1.0F);
    CHECK_FLOAT(carried.y, 2.0F);
    CHECK_FLOAT(carried.z, 3.0F);
    GOES(EGGMAN_PUSH, EGGMAN_JUMP, ACTION_JUMP);
    GOES(EGGMAN_BACK, EGGMAN_JUMP, ACTION_JUMP);
    work.flags |= PLAYER_ON_PATH;
    GOES(EGGMAN_PATH, EGGMAN_JUMP, ACTION_JUMP);
    CHECK_INT(work.flags & PLAYER_ON_PATH, 0);
    CHECK_INT(sounds, 6);
}

TEST(a_held_jump_rises_and_then_falls)
{
    setup(EGGMAN_JUMP);
    work.flags = PLAYER_ATTACKING;
    motion.speed.y = 0.1F;
    record.anim.action = ACTION_JUMP;
    record.speed.y = 1.0F;
    GOES(EGGMAN_JUMP, EGGMAN_JUMP, ACTION_JUMP);
    CHECK_FLOAT(record.speed.y, 1.0F);
    hold = TRUE;
    GOES(EGGMAN_JUMP, EGGMAN_JUMP, ACTION_JUMP);
    CHECK_NEAR(record.speed.y, 1.08F, 0.0001F);
    motion.speed.y = 0.0F;
    GOES(EGGMAN_JUMP, EGGMAN_JUMP, ACTION_FALL_START);
    record.anim.action = ACTION_FALL;
    GOES(EGGMAN_JUMP, EGGMAN_JUMP, ACTION_FALL);
    CHECK_INT(work.flags & PLAYER_ATTACKING, PLAYER_ATTACKING);
}

TEST(springs_and_launches_end_as_he_stops_rising)
{
    setup(EGGMAN_SPRING);
    work.flags = 0;
    motion.speed.y = 0.1F;
    GOES(EGGMAN_SPRING, EGGMAN_SPRING, 0);
    GOES(EGGMAN_LAUNCH, EGGMAN_LAUNCH, 0);
    motion.speed.y = 0.0F;
    GOES(EGGMAN_SPRING, EGGMAN_FALL, ACTION_FALL_START);
    record.anim.action = 0;
    GOES(EGGMAN_LAUNCH, EGGMAN_FALL, ACTION_FALL_START);
}

static void lands(int mode, Bool attacking)
{
    motion.aim.x = 0x100;
    motion.aim.z = 0x200;
    work.ang.x = work.ang.z = 0;
    work.flags = PLAYER_ON_LAND | PLAYER_ATTACKING;
    stick = stick_back = FALSE;
    record.speed.x = 0.0F;
    GOES(mode, EGGMAN_STAND, ACTION_LAND);
    CHECK_INT(work.ang.x, 0x100);
    CHECK_INT(work.ang.z, 0x200);
    CHECK_INT(!!(work.flags & PLAYER_ATTACKING), attacking);
    work.ang.x = work.ang.z = 0;
    stick = TRUE;
    record.speed.x = 2.5F;
    GOES(mode, EGGMAN_WALK, ACTION_RUN);
    CHECK_INT(work.ang.x, 0x100);
    CHECK_INT(work.ang.z, 0x200);
}

TEST(landing_he_stands_walks_or_skids)
{
    setup(EGGMAN_JUMP);
    lands(EGGMAN_JUMP, FALSE);
    lands(EGGMAN_FALL, TRUE);
    lands(EGGMAN_HURT, TRUE);
    stick_back = TRUE;
    GOES(EGGMAN_JUMP, EGGMAN_STOP, ACTION_SKID);
    GOES(EGGMAN_FALL, EGGMAN_STOP, ACTION_SKID);
    /* hurt, he doesn't skid */
    GOES(EGGMAN_HURT, EGGMAN_WALK, ACTION_RUN);
    record.speed.x = 0.0F;
    GOES(EGGMAN_JUMP, EGGMAN_WALK, ACTION_WALK);
    GOES(EGGMAN_FALL, EGGMAN_WALK, ACTION_WALK);
}

TEST(off_the_ground_he_falls_or_stays_a_ball)
{
    static const int modes[] = {EGGMAN_STAND, EGGMAN_WALK, EGGMAN_STOP,
                                EGGMAN_PUSH,  EGGMAN_BACK, EGGMAN_PATH};
    unsigned i;

    setup(EGGMAN_STAND);
    for (i = 0; i < sizeof modes / sizeof modes[0]; i++) {
        work.flags = PLAYER_ON_PATH;
        record.anim.action = ACTION_STAND;
        GOES(modes[i], EGGMAN_FALL, ACTION_FALL);
        CHECK_INT(!(work.flags & PLAYER_ON_PATH), modes[i] == EGGMAN_PATH);
        work.flags = PLAYER_BALL;
        motion.speed.y = 1.0F;
        record.anim.action = ACTION_STAND;
        if (modes[i] == EGGMAN_PATH) {
            /* on a path he is uncurled first */
            GOES(EGGMAN_PATH, EGGMAN_FALL, ACTION_FALL);
        } else {
            GOES(modes[i], EGGMAN_JUMP, ACTION_STAND);
        }
    }
    record.anim.action = ACTION_STAND;
    work.flags = PLAYER_ON_TASK;
    GOES(EGGMAN_STAND, EGGMAN_STAND, ACTION_STAND);
}

TEST(the_stick_back_at_a_trot_skids_him_round)
{
    setup(EGGMAN_WALK);
    stick = stick_back = TRUE;
    record.speed.x = 0.9F;
    GOES(EGGMAN_WALK, EGGMAN_WALK, ACTION_WALK);
    record.speed.x = 1.0F;
    GOES(EGGMAN_WALK, EGGMAN_STOP, ACTION_SKID);
    record.speed.x = 0.0F;
    motion.aim.y = 0x4000;
    work.mode = EGGMAN_STOP;
    CHECK_STR(step(), "bAcst");
    CHECK_INT(work.mode, EGGMAN_WALK);
    CHECK_INT(record.anim.action, ACTION_TURN);
    CHECK_INT(work.ang.y, 0x4000);
    /* the skid over, he stands */
    stick_back = FALSE;
    record.anim.action = ACTION_SKID;
    GOES(EGGMAN_STOP, EGGMAN_STOP, ACTION_SKID);
    record.anim.action = ACTION_STAND;
    GOES(EGGMAN_STOP, EGGMAN_STAND, ACTION_STAND);
}

TEST(he_pushes_a_solid_shape_he_faces)
{
    setup(EGGMAN_WALK);
    stick = TRUE;
    record.speed.x = 0.5F;
    facing = PLAYER_WALL_HEAD_ON;
    other_shape.push = PUSH_ALL;
    collision.flags = COLLISION_PUSHED | COLLISION_HIT_SIDE;
    GOES(EGGMAN_WALK, EGGMAN_PUSH, ACTION_PUSH);
    CHECK_STR(calls, "gUcs");
    record.anim.action = 0;
    collision.flags = COLLISION_PUSHED;
    GOES(EGGMAN_WALK, EGGMAN_WALK, ACTION_WALK);
    collision.flags = COLLISION_HIT_SIDE;
    GOES(EGGMAN_WALK, EGGMAN_WALK, ACTION_WALK);
    collision.flags = COLLISION_PUSHED | COLLISION_HIT_SIDE;
    other_shape.push = 0;
    GOES(EGGMAN_WALK, EGGMAN_WALK, ACTION_WALK);
    other_shape.push = PUSH_ALL;
    facing = PLAYER_WALL_ASKEW;
    GOES(EGGMAN_WALK, EGGMAN_WALK, ACTION_WALK);
    facing = PLAYER_WALL_HEAD_ON;
    work.flags |= PLAYER_HURT;
    TASK_TIMER(&work) = 0;
    GOES(EGGMAN_WALK, EGGMAN_WALK, ACTION_WALK);
}

TEST(he_pushes_while_the_stick_is_into_the_wall)
{
    setup(EGGMAN_PUSH);
    stick = TRUE;
    into = PLAYER_WALL_HEAD_ON;
    record.anim.action = ACTION_PUSH;
    GOES(EGGMAN_PUSH, EGGMAN_PUSH, ACTION_PUSH);
    into = PLAYER_WALL_ASKEW;
    work.flags |= PLAYER_HOLDING;
    GOES(EGGMAN_PUSH, EGGMAN_PUSH, ACTION_PUSH);
    work.flags &= ~PLAYER_HOLDING;
    GOES(EGGMAN_PUSH, EGGMAN_WALK, ACTION_WALK);
    into = PLAYER_WALL_AWAY;
    record.anim.action = ACTION_PUSH;
    GOES(EGGMAN_PUSH, EGGMAN_WALK, ACTION_WALK);
    stick = FALSE;
    GOES(EGGMAN_PUSH, EGGMAN_STAND, ACTION_STAND);
}

TEST(a_path_carries_him_above_a_trot)
{
    setup(EGGMAN_PATH);
    work.flags |= PLAYER_ON_PATH | PLAYER_ATTACKING;
    record.speed.x = 1.0F;
    stick = TRUE;
    GOES(EGGMAN_PATH, EGGMAN_PATH, ACTION_WALK);
    CHECK_INT(work.flags & (PLAYER_ATTACKING | PLAYER_ON_PATH), PLAYER_ON_PATH);
    record.speed.x = 0.9F;
    GOES(EGGMAN_PATH, EGGMAN_WALK, ACTION_WALK);
    CHECK_INT(work.flags & PLAYER_ON_PATH, 0);
}

TEST(a_spin_on_a_path_uncurls_when_slow)
{
    setup(EGGMAN_PATH_SPIN);
    work.flags |= PLAYER_ON_PATH;
    record.speed.x = PLAYER_SPIN_SPEED;
    GOES(EGGMAN_PATH_SPIN, EGGMAN_PATH_SPIN, ACTION_STAND);
    CHECK_INT(work.flags & PLAYER_ON_PATH, PLAYER_ON_PATH);
    record.speed.x = 1.8F;
    work.ang.x = work.ang.z = 5;
    GOES(EGGMAN_PATH_SPIN, EGGMAN_PATH_SPIN, ACTION_JUMP);
    CHECK_INT(work.flags & (PLAYER_ON_PATH | PLAYER_ATTACKING),
              PLAYER_ATTACKING);
    CHECK_FLOAT(record.action_speed, 2.0F);
    CHECK_INT(work.ang.x, 0);
    CHECK_INT(work.ang.z, 0);
    work.flags = PLAYER_ON_PATH;
    work.ang.x = work.ang.z = 5;
    GOES(EGGMAN_PATH_SPIN, EGGMAN_FALL, ACTION_JUMP);
    CHECK_INT(work.flags & (PLAYER_ON_PATH | PLAYER_ATTACKING),
              PLAYER_ATTACKING);
    CHECK_INT(work.ang.x, 0);
    CHECK_INT(work.ang.z, 0);
}

TEST(his_timer_guards_him_and_blinks_him)
{
    setup(EGGMAN_POSE);
    TASK_TIMER(&work) = 3;
    work.flags = PLAYER_ON_LAND | PLAYER_HURT | PLAYER_RECOILING;
    step();
    CHECK_INT(TASK_TIMER(&work), 2);
    CHECK_INT(work.flags & (PLAYER_HURT | PLAYER_RECOILING), PLAYER_RECOILING);
    CHECK_PTR(drawn, &eggman_stand_action);
    drawn = NULL;
    step();
    CHECK_PTR(drawn, NULL);
    step();
    CHECK_PTR(drawn, &eggman_stand_action);
    CHECK_INT(work.flags & PLAYER_RECOILING, PLAYER_RECOILING);
    work.flags |= PLAYER_HURT;
    step();
    CHECK_INT(TASK_TIMER(&work), 0);
    CHECK_INT(work.flags & (PLAYER_HURT | PLAYER_RECOILING), PLAYER_HURT);
    /* hit this step, he waits a step to land */
    TASK_TIMER(&work) = PLAYER_HURT_STEPS + 1;
    GOES(EGGMAN_HURT, EGGMAN_HURT, 0);
    GOES(EGGMAN_HURT, EGGMAN_STAND, ACTION_LAND);
}

TEST(backing_he_walks_once_he_goes_forward)
{
    setup(EGGMAN_BACK);
    record.speed.x = -0.1F;
    GOES(EGGMAN_BACK, EGGMAN_BACK, 0);
    stick = TRUE;
    record.speed.x = 0.0F;
    GOES(EGGMAN_BACK, EGGMAN_WALK, ACTION_WALK);
    stick = FALSE;
    GOES(EGGMAN_BACK, EGGMAN_STAND, ACTION_STAND);
}

TEST(an_events_paths_take_him_and_let_him_go)
{
    static const int modes[] = {
        EGGMAN_STAND, EGGMAN_WALK, EGGMAN_PATH, EGGMAN_PATH_SPIN,
        EGGMAN_JUMP,  EGGMAN_FALL, EGGMAN_STOP, EGGMAN_PUSH,
        EGGMAN_HURT,  EGGMAN_BACK, EGGMAN_POSE,
    };
    unsigned i;

    setup(EGGMAN_STAND);
    event.paths = (void *)&event;
    for (i = 0; i < sizeof modes / sizeof modes[0]; i++) {
        work.flags = PLAYER_ON_LAND | PLAYER_ON_PATH | PLAYER_ATTACKING;
        GOES(modes[i], EGGMAN_EVENT, 0);
        CHECK_STR(calls, "e");
        CHECK_INT(work.flags & (PLAYER_ON_PATH | PLAYER_ATTACKING), 0);
    }
    GOES(EGGMAN_EVENT, EGGMAN_EVENT, 0);
    event.paths = NULL;
    motion.aim.x = 7;
    motion.aim.z = 8;
    GOES(EGGMAN_EVENT, EGGMAN_STAND, ACTION_STAND);
    CHECK_INT(work.ang.x, 7);
    CHECK_INT(work.ang.z, 8);
    /* a request holds his mode */
    work.flags = PLAYER_ON_LAND | PLAYER_REQUEST;
    jump = TRUE;
    GOES(EGGMAN_STAND, EGGMAN_STAND, ACTION_STAND);
}

TEST(an_events_action_drives_or_turns_him)
{
    setup(EGGMAN_STAND);
    event.paths = (void *)&event;
    event.move.ang.y = 0x100;
    work.ang.y = 0x30;
    event.action = EVENT_ACTION_RUN;
    GOES(EGGMAN_STAND, EGGMAN_STAND, 0);
    CHECK_INT(work.flags & PLAYER_EVENT_DRIVEN, PLAYER_EVENT_DRIVEN);
    CHECK_INT(eggman_follow_event(&work, &motion, &record), TRUE);
    event.action = EVENT_ACTION_TURN_TO;
    CHECK_INT(eggman_follow_event(&work, &motion, &record), TRUE);
    CHECK_INT(heading, 0x100);
    CHECK_INT(work.flags & PLAYER_EVENT_DRIVEN, PLAYER_EVENT_DRIVEN);
    event.action = EVENT_ACTION_TURN_BY;
    CHECK_INT(eggman_follow_event(&work, &motion, &record), TRUE);
    CHECK_INT(heading, 0x130);
    event.action = EVENT_ACTION_TURN_TO + 1;
    CHECK_INT(eggman_follow_event(&work, &motion, &record), FALSE);
    CHECK_INT(work.flags & PLAYER_EVENT_DRIVEN, 0);
    event.action = EVENT_ACTION_DONE;
    eggman_follow_event(&work, &motion, &record);
    CHECK_INT(work.flags & PLAYER_EVENT_DRIVEN, PLAYER_EVENT_DRIVEN);
    work.flags = 0;
    event.action = EVENT_ACTION_MOVE;
    eggman_follow_event(&work, &motion, &record);
    CHECK_INT(work.flags, PLAYER_EVENT_DRIVEN);
    work.flags = 0;
    event.action = EVENT_ACTION_PUSH;
    eggman_follow_event(&work, &motion, &record);
    CHECK_INT(work.flags, PLAYER_EVENT_DRIVEN);
}

TEST(on_top_of_a_task_he_stands_on_it)
{
    setup(EGGMAN_POSE);
    work.ang.x = 3;
    work.flags = COLLISION_ON_TOP;
    motion.speed.y = 0.1F;
    step();
    CHECK_INT(work.flags & PLAYER_ON_TASK, 0);
    motion.speed.y = 0.0F;
    step();
    CHECK_INT(work.flags & PLAYER_ON_TASK, PLAYER_ON_TASK);
    CHECK_INT(work.ang.x, 3);
}

TEST(x_enters_the_edit_mode_and_a_leaves_it)
{
    setup(EGGMAN_STAND);
    work.pos.x = 1.0F;
    work.flags |= PLAYER_ON_PATH | PLAYER_REQUEST | PLAYER_BALL;
    pad_records[0].press = PDD_DGT_TX;
    GOES(EGGMAN_STAND, EGGMAN_EDIT, 0);
    CHECK_INT(work.flags, PLAYER_ON_LAND);
    CHECK_FLOAT(work.pos.x, 1.0F);
    pad_records[0].press = PDD_DGT_TB;
    GOES(EGGMAN_EDIT, EGGMAN_EDIT, 0);
    CHECK_INT(placed, 1);
    pad_records[0].press = PDD_DGT_TA;
    stick = TRUE;
    GOES(EGGMAN_EDIT, EGGMAN_WALK, ACTION_WALK);
}

static void fly(int x, int y)
{
    work.pos.x = work.pos.y = work.pos.z = 0.0F;
    pad_records[0].x1 = x;
    pad_records[0].y1 = y;
    work.mode = EGGMAN_EDIT;
    step();
}

TEST(the_edit_mode_flies_him_by_the_stick)
{
    setup(EGGMAN_EDIT);
    fly(12, 12);
    CHECK_FLOAT(work.pos.x, 0.0F);
    CHECK_FLOAT(work.pos.z, 0.0F);
    fly(13, 0);
    CHECK_NEAR(work.pos.x, 5.0F, 0.001F);
    CHECK_NEAR(work.pos.z, 0.0F, 0.001F);
    fly(-13, 0);
    CHECK_NEAR(work.pos.x, -5.0F, 0.001F);
    fly(0, 13);
    CHECK_NEAR(work.pos.z, 5.0F, 0.001F);
    fly(0, -13);
    CHECK_NEAR(work.pos.z, -5.0F, 0.001F);
    /* the camera's heading turns it */
    camera_body.ang.y = 0x4000;
    fly(127, 0);
    CHECK_NEAR(work.pos.x, 0.0F, 0.001F);
    CHECK_NEAR(work.pos.z, -5.0F, 0.001F);
    CHECK_FLOAT(work.pos.y, 0.0F);
    /* holding X, it moves him up and down */
    pad_records[0].on = PDD_DGT_TX;
    fly(0, 13);
    CHECK_NEAR(work.pos.y, -5.0F, 0.001F);
    fly(0, -100);
    CHECK_NEAR(work.pos.y, 5.0F, 0.001F);
    fly(0, 12);
    CHECK_FLOAT(work.pos.y, 0.0F);
    fly(100, 0);
    CHECK_FLOAT(work.pos.y, 0.0F);
    fly(-100, 0);
    CHECK_FLOAT(work.pos.x, 0.0F);
}

TEST(he_is_drawn_from_his_middle)
{
    setup(EGGMAN_POSE);
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    record.anim.action = ACTION_RUN;
    record.anim.frame = 2.5F;
    step();
    CHECK_PTR(drawn, &eggman_run_action);
    CHECK_FLOAT(drawn_frame, 2.5F);
    CHECK_NEAR(at[12], 1.0F, 0.001F);
    CHECK_NEAR(at[13], 7.0F, 0.001F);
    CHECK_NEAR(at[14], 3.0F, 0.001F);
    CHECK_NEAR(at[0], -1.0F, 0.001F);
    CHECK_NEAR(shape.center.y, 7.0F, 0.001F);
    /* upside down, his middle is below */
    work.ang.z = 0x8000;
    step();
    CHECK_NEAR(shape.center.y, -3.0F, 0.001F);
    work.ang.z = 0;
    work.ang.x = 0x4000;
    step();
    CHECK_NEAR(shape.center.x, 1.0F, 0.001F);
    CHECK_NEAR(shape.center.y, 2.0F, 0.001F);
    CHECK_NEAR(shape.center.z, 8.0F, 0.001F);
    /* his heading turns the model, not the lean */
    work.ang.y = 0x4000;
    step();
    CHECK_NEAR(shape.center.x, 1.0F, 0.001F);
    CHECK_NEAR(shape.center.z, 8.0F, 0.001F);
    CHECK_INT(_stack_size_, 1);
}

TEST(he_is_drawn_blending_unposed_or_by_an_event)
{
    static NJS_ACTION blend;

    setup(EGGMAN_POSE);
    record.anim.blend = &blend;
    record.anim.state = PLAYER_ANIM_BLENDING;
    step();
    CHECK_PTR(drawn, &blend);
    drawn = NULL;
    event.motions = (void *)&event;
    step();
    CHECK_PTR(drawn, NULL);
    CHECK_INT(stub_calls("event_motions_draw"), 1);
    event.motions = NULL;
    pad_records[0].on = PDD_DGT_TX;
    work.mode = EGGMAN_EDIT;
    drawn_frame = 0.0F;
    step();
    CHECK_FLOAT(drawn_frame, -1.0F);
    CHECK_PTR(drawn, NULL);
    CHECK_PTR(tree, eggman_stand_action.object);
}
