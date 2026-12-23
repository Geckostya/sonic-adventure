/* modules/tikal_prog/tikal.c: Tikal as a player: how each mode moves her and
 * what takes her from one to another, the requests and events she follows,
 * her edit mode, her draw, and the tasks of her mouth, head and eyes */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "tikal_prog/tikal.c"

/* heap_calloc gives her look too, on the repair's side */
#define OWN_HEAP_CALLOC
#include "modules/b_chaos0/children.h"

static char fight_log[2048];
static NJS_MATRIX stack[16];
static struct player record;
static struct event_work event;
static struct task_work view;
static NJS_ACTION acts[ACTION_COUNT], blend;
static struct event_motion *playing;
static struct event_path_entry *running;
static Bool stick, back, holds;
static enum player_jump jump;
static NJS_ACTION *drawn;
static NJS_POINT3 drawn_at, drawn_ahead;
static int palette, no_room;
static NJS_VECTOR dir, facing;
static Angle seen_y, seen_z;
static struct player_look eyes;

#define TIKAL (&children[0].task)
#define BODY CHILD(0)
#define MOTION (&children[0].motion)

static void say(const char *format, ...)
{
    size_t used = strlen(fight_log);
    va_list list;

    va_start(list, format);
    vsnprintf(fight_log + used, sizeof fight_log - used, format, list);
    va_end(list);
}

#define CHECK_LOG(text)                                                        \
    do {                                                                       \
        CHECK_STR(fight_log, (text));                                          \
        fight_log[0] = 0;                                                      \
    } while (0)

/* ---- the fakes -------------------------------------------------------------
 */

#define MOVES(name, short)                                                     \
    void name(struct task_work *work, struct task_motion *motion,              \
              struct player *of)                                               \
    {                                                                          \
        CHECK_PTR(work, BODY);                                                 \
        CHECK_PTR(motion, MOTION);                                             \
        CHECK_PTR(of, &record);                                                \
        say(short ";");                                                        \
    }

MOVES(player_accel_ground, "ground")
MOVES(player_accel_air, "air")
MOVES(player_accel_brake, "brake")
MOVES(player_accel_launched, "launched")
MOVES(player_accel_roll, "roll")
MOVES(player_apply_accel, "accel")
MOVES(player_take_speed, "take")
MOVES(player_turn_upright, "upright")
MOVES(player_update_welds, "welds")
MOVES(player_finish_step, "finish")

void player_turn_to_stick(struct task_work *work, struct task_motion *motion,
                          struct player *of)
{
    CHECK_PTR(work, BODY);
    CHECK_PTR(of, &record);
    motion->aim.y = 0x5000;
    say("turn;");
}

int player_collide(struct task_work *work, struct task_motion *motion,
                   struct player *of)
{
    CHECK_PTR(work, BODY);
    CHECK_PTR(motion, MOTION);
    CHECK_PTR(of, &record);
    say("collide;");
    return 0;
}

static Bool target;

Bool player_steer_to_target(struct task_work *work, struct task_motion *motion,
                            struct player *of)
{
    CHECK_PTR(work, BODY);
    CHECK_PTR(motion, MOTION);
    CHECK_PTR(of, &record);
    return target;
}

void player_init(int player, struct task *task)
{
    CHECK_INT(player, 1);
    task->motion->record = &record;
    say("init;");
}

void player_free(int player)
{
    say("free %d;", player);
}

void player_anim_step(struct player_anim *anim)
{
    CHECK_PTR(anim, &record.anim);
    say("anim;");
}

Bool player_read_stick(struct task_work *work, Angle *ang, Float *stroke)
{
    CHECK_PTR(work, BODY);
    CHECK_PTR(ang, NULL);
    CHECK_PTR(stroke, NULL);
    return stick;
}

Bool player_stick_back_or_end_event(struct task_work *work,
                                    struct task_motion *motion)
{
    CHECK_PTR(work, BODY);
    CHECK_PTR(motion, MOTION);
    return back;
}

Bool player_count_jump_hold(struct task_work *work, struct player *of)
{
    CHECK_PTR(work, BODY);
    CHECK_PTR(of, &record);
    return holds;
}

enum player_jump player_jump_pressed(struct task_work *work, struct player *of)
{
    CHECK_PTR(work, BODY);
    CHECK_PTR(of, &record);
    return jump;
}

void player_set_accel(Sint8 player, Float x, Float y, Float z)
{
    say("push %d %g %g %g;", player, x, y, z);
}

void player_set_heading(Sint8 player, Angle ang)
{
    say("heading %d %x;", player, ang);
}

void player_clear_speed(struct task_motion *motion, struct player *of)
{
    CHECK_PTR(of, &record);
    say(motion == NULL ? "still;" : "stop;");
}

void event_paths_step(struct task_work *work)
{
    CHECK_PTR(work, BODY);
    say("path;");
}

void event_motions_draw(struct task_work *work)
{
    CHECK_PTR(work, BODY);
    say("motions;");
}

void shadow_update(struct task_work *work, struct shadow *shadow)
{
    CHECK_PTR(work, BODY);
    CHECK_PTR(shadow, &record.shadow);
    say("shadow;");
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    say("sound %d;", se);
    return 0;
}

void sound_stop_id(int id)
{
    CHECK_INT(id, (int)BODY);
    say("quiet;");
}

void texture_load_character(int character)
{
    say("load %d;", character == CHARACTER_TIKAL);
}

void texture_release_character(int character)
{
    say("release %d;", character == CHARACTER_TIKAL);
}

void stage_place_player(struct task_work *work)
{
    CHECK_PTR(work, BODY);
    say("place;");
}

void *heap_alloc(int size)
{
    static struct player_look_motion look;

    CHECK_INT(size, (int)sizeof look);
    if (no_room) {
        return NULL;
    }
    memset(&look, 0xcc, sizeof look);
    return &look;
}

/* a child's record, as children.h's, or her look, which the repair takes
 * cleared */
void *heap_calloc(int count, int size)
{
    static struct player_look_motion look;

    if (count * size == (int)sizeof look) {
        if (no_room) {
            return NULL;
        }
        memset(&look, 0, sizeof look);
        return &look;
    }
    if (no_memory) {
        return NULL;
    }
    CHECK(records < CHILDREN);
    CHECK(count * size <= (int)sizeof children[0].record);
    return &children[records++].record;
}

void draw_attr_save(void)
{
    say("save;");
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    CHECK_INT(and_attr, 0);
    CHECK_INT(or_attr, NJD_FLAG_IGNORE_SPECULAR);
}

void draw_attr_restore(void)
{
    CHECK_INT(palette, 0);
    say("restore;");
}

void draw_set_palette(int to)
{
    palette = to;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &tikal_texlist);
    return 0;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 ahead = {1.0F, 0.0F, 0.0F};

    CHECK_FLOAT(frame, record.anim.frame);
    CHECK_INT(palette, DRAW_PLAYER_PALETTE);
    drawn = action;
    njCalcPoint(NULL, &origin, &drawn_at);
    njCalcPoint(NULL, &ahead, &drawn_ahead);
}

Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

/* the head takes half of its aim */
void player_look_turn_head(struct player_look *look)
{
    look->head_y = look->head_aim_y / 2;
    look->head_z = look->head_aim_z / 2;
    say("head;");
}

void player_look_turn_eyes(struct player_look *look)
{
    eyes = *look;
    say("eyes;");
}

void player_turn_to_world(struct task_work *work, NJS_VECTOR *vector)
{
    CHECK_PTR(work, BODY);
    CHECK_FLOAT(vector->x, 1.0F);
    CHECK_FLOAT(vector->y, 0.0F);
    CHECK_FLOAT(vector->z, 0.0F);
    vector->z = 7.0F; /* a mark, to be handed on */
}

void vector_get_angles(const NJS_VECTOR *of, const NJS_VECTOR *from,
                       Angle angles[3])
{
    dir = *of;
    facing = *from;
    angles[0] = 0x123;
    angles[1] = seen_y;
    angles[2] = seen_z;
}

/* ---- the setting
 * --------------------------------------------------------------- */

static void begin(int mode, int action)
{
    int i;

    children_begin();
    memset(&record, 0, sizeof record);
    memset(&event, 0, sizeof event);
    memset(&view, 0, sizeof view);
    memset(pad_records, 0, sizeof pad_records);
    njInitMatrix(stack, 16, 0);
    fight_log[0] = 0;
    stick = back = holds = target = FALSE;
    jump = 0;
    no_room = 0;
    drawn = NULL;
    camera_work = &view;
    pad_action_buttons = PDD_DGT_TB;
    record.consts.radius = 4.0F;
    record.consts.center_y = 5.0F;
    record.consts.trot_speed = 2.0F;
    record.consts.running_speed = 3.0F;
    record.consts.launch_speed = 2.5F;
    record.consts.jump_speed = 1.5F;
    record.consts.jump_hold_speed = 0.5F;
    record.anim.actions = tikal_actions;
    record.anim.action = (Uint16)action;
    record.anim.blend = &blend;
    for (i = 0; i < ACTION_COUNT; i++) {
        tikal_actions[i].action = &acts[i];
    }
    task_create(TASK_WORK, 1, tikal_player_step);
    MOTION->record = mode == TIKAL_INIT ? NULL : &record;
    collision_init(TIKAL, tikal_shapes, COLLISION_PLAYER, 1, 1);
    children[0].collision.owner = TIKAL;
    PLAYER_VARS(BODY)->player = 1;
    BODY->event = &event;
    BODY->mode = (Sint8)mode;
    BODY->flags = PLAYER_ON_LAND;
}

static void choose(void)
{
    tikal_choose_mode(BODY, MOTION, &record);
}

/* ---- her step
 * ------------------------------------------------------------------------- */

TEST(she_starts_standing_with_her_mouth_and_look)
{
    begin(TIKAL_INIT, 77);
    record.anim.welds = NULL;
    TIKAL->step(TIKAL);
    CHECK(strncmp(fight_log, "init;load 1;anim;", 17) == 0);
    CHECK_INT(BODY->mode, TIKAL_STAND);
    CHECK_INT(PLAYER_VARS(BODY)->character, CHARACTER_TIKAL);
    CHECK_INT(record.anim.action, ACTION_STAND);
    CHECK_PTR(record.anim.actions, tikal_actions);
    CHECK_PTR(record.anim.welds, tikal_welds);
    CHECK_FLOAT(children[0].shapes[0].radius, 4.0F);
    CHECK_INT(children[0].collision.kind, COLLISION_PLAYER);
    CHECK_PTR(TIKAL->destructor, tikal_destroy);
    CHECK_PTR(TIKAL->draw, tikal_draw);
    CHECK_INT(made, 3);
    CHECK_PTR(children[1].task.step, tikal_look_step);
    CHECK_INT(PLAYER_VARS(CHILD(1))->player, 1);
    CHECK_PTR(children[2].task.step, tikal_mouth_start);
    CHECK_INT(PLAYER_VARS(CHILD(2))->player, 1);
}

TEST(each_mode_moves_her_its_own_way)
{
#define REST "accel;collide;take;"
#define END "anim;welds;save;restore;shadow;finish;"
    static const struct {
        int mode;
        const char *log;
    } cases[] = {
        {TIKAL_STAND, "turn;ground;" REST END},
        {TIKAL_WALK, "ground;" REST END},
        {TIKAL_JUMP, "upright;air;" REST END},
        {TIKAL_SPRING, "air;" REST END},
        {TIKAL_LAUNCH, "air;" REST END},
        {TIKAL_FALL, "upright;air;" REST END},
        {TIKAL_STOP, "brake;" REST END},
        {TIKAL_POSE, END},
        {TIKAL_EVENT, "path;" END},
        {TIKAL_DOWN, "upright;roll;" REST END},
        {TIKAL_EDIT, END},
    };
    int i;

    for (i = 0; i < 11; i++) {
        begin(cases[i].mode,
              cases[i].mode == TIKAL_STOP ? ACTION_SKID : ACTION_STAND);
        stick = cases[i].mode == TIKAL_WALK;
        event.paths = cases[i].mode == TIKAL_EVENT
                          ? (struct event_path_entry *)&running
                          : NULL;
        if (cases[i].mode == TIKAL_JUMP || cases[i].mode == TIKAL_FALL) {
            BODY->flags = 0;
        }
        MOTION->speed.y = 1.0F;
        TIKAL->step(TIKAL);
        CHECK_INT(BODY->mode, cases[i].mode);
        CHECK_LOG(cases[i].log);
        CHECK_INT(registered, 1);
    }
}

TEST(a_target_steers_her_jumps_and_falls)
{
    static const int modes[2] = {TIKAL_JUMP, TIKAL_FALL};
    int i;

    for (i = 0; i < 2; i++) {
        begin(modes[i], ACTION_JUMP);
        BODY->flags = 0;
        target = TRUE;
        TIKAL->step(TIKAL);
        CHECK_LOG("upright;" REST END);
    }
}

TEST(a_launch_is_beyond_her_control_while_fast)
{
    begin(TIKAL_LAUNCH, ACTION_JUMP);
    MOTION->speed.y = 1.0F;
    record.speed.y = 2.5F;
    TIKAL->step(TIKAL);
    CHECK_LOG("launched;" REST END);
    record.speed.y = 2.4F;
    TIKAL->step(TIKAL);
    CHECK_LOG("air;" REST END);
}

TEST(a_turn_ends_with_a_trot)
{
    begin(TIKAL_WALK, ACTION_WALK);
    stick = TRUE;
    record.anim.previous = ACTION_TURN;
    record.anim.current = ACTION_TURN;
    TIKAL->step(TIKAL);
    CHECK_FLOAT(record.speed.x, 0.0F);
    record.anim.current = ACTION_WALK;
    TIKAL->step(TIKAL);
    CHECK_FLOAT(record.speed.x, 2.0F);
    record.anim.previous = ACTION_WALK;
    TIKAL->step(TIKAL);
    CHECK_FLOAT(record.speed.x, 2.0F);
}

TEST(coming_down_on_a_task_she_stands_on_it)
{
    static const struct {
        int flags;
        Float speed;
        Bool on;
    } cases[] = {{COLLISION_ON_TOP, 0.0F, TRUE},
                 {COLLISION_ON_TOP, -1.0F, TRUE},
                 {COLLISION_ON_TOP, 0.1F, FALSE},
                 {0, -1.0F, FALSE}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(TIKAL_POSE, ACTION_STAND);
        BODY->flags = (Sint16)cases[i].flags;
        BODY->ang.x = 0x100;
        MOTION->speed.y = cases[i].speed;
        TIKAL->step(TIKAL);
        CHECK_INT((BODY->flags & PLAYER_ON_TASK) != 0, cases[i].on);
        CHECK_INT(BODY->ang.x, 0x100); /* the tilt it copies is her own */
    }
}

TEST(x_puts_her_in_the_edit_mode)
{
    begin(TIKAL_DOWN, ACTION_FALL);
    BODY->flags = PLAYER_ON_PATH | PLAYER_REQUEST | PLAYER_ON_LAND;
    pad_records[0].press = PDD_DGT_TX; /* another's pad */
    TIKAL->step(TIKAL);
    CHECK_INT(BODY->mode, TIKAL_DOWN);
    pad_records[1].press = PDD_DGT_TX;
    TIKAL->step(TIKAL);
    CHECK_INT(BODY->mode, TIKAL_EDIT);
    CHECK_INT(BODY->flags, PLAYER_ON_LAND);
}

TEST(her_shape_lies_at_her_middle_as_she_tilts)
{
    begin(TIKAL_POSE, ACTION_STAND);
    BODY->pos.x = 10.0F;
    BODY->pos.y = 20.0F;
    BODY->pos.z = 30.0F;
    tikal_move_shape(BODY, MOTION, &record);
    CHECK_FLOAT(children[0].shapes[0].center.x, 10.0F);
    CHECK_FLOAT(children[0].shapes[0].center.y, 25.0F);
    CHECK_FLOAT(children[0].shapes[0].center.z, 30.0F);
    BODY->ang.z = 0x4000;
    tikal_move_shape(BODY, MOTION, &record);
    CHECK_NEAR(children[0].shapes[0].center.x, 5.0F, 1e-3F);
    CHECK_NEAR(children[0].shapes[0].center.y, 20.0F, 1e-3F);
    BODY->ang.z = 0;
    BODY->ang.x = 0x4000;
    tikal_move_shape(BODY, MOTION, &record);
    CHECK_NEAR(children[0].shapes[0].center.y, 20.0F, 1e-3F);
    CHECK_NEAR(children[0].shapes[0].center.z, 35.0F, 1e-3F);
}

TEST(her_destructor_frees_her_player)
{
    begin(TIKAL_STAND, ACTION_STAND);
    tikal_destroy(TIKAL);
    CHECK_LOG("free 1;quiet;release 1;");
}

/* ---- from mode to mode
 * --------------------------------------------------------------------- */

TEST(standing_she_falls_jumps_or_walks)
{
    begin(TIKAL_STAND, ACTION_STAND);
    choose();
    CHECK_INT(BODY->mode, TIKAL_STAND);
    stick = TRUE;
    choose();
    CHECK_INT(BODY->mode, TIKAL_WALK);
    CHECK_INT(record.anim.action, ACTION_WALK);
    begin(TIKAL_STAND, ACTION_STAND);
    stick = TRUE;
    jump = 1; /* a jump comes before the walk, and a fall before both */
    choose();
    CHECK_INT(BODY->mode, TIKAL_JUMP);
    begin(TIKAL_STAND, ACTION_STAND);
    jump = 1;
    BODY->flags = 0;
    choose();
    CHECK_INT(BODY->mode, TIKAL_FALL);
    CHECK_INT(record.anim.action, ACTION_FALL);
    CHECK_LOG("");
}

TEST(a_jump_takes_her_ground_tasks_speed)
{
    struct task ground;
    struct task_force force;
    int i;

    memset(&ground, 0, sizeof ground);
    memset(&force, 0, sizeof force);
    force.speed.x = 1.0F;
    force.speed.y = 2.0F;
    force.speed.z = 3.0F;
    for (i = 0; i < 3; i++) {
        begin(TIKAL_STAND, ACTION_STAND);
        BODY->flags = PLAYER_ON_GROUND;
        record.jump_steps = 9;
        ground.force = i == 2 ? &force : NULL;
        record.ground_task = i == 0 ? NULL : &ground;
        jump = 1;
        choose();
        CHECK_LOG(i == 2 ? "push 1 1 2 3;sound 17;" : "sound 17;");
        CHECK_FLOAT(record.speed.y, 1.5F);
        CHECK_INT(record.anim.action, ACTION_JUMP);
        CHECK_INT(record.jump_steps, 0);
        CHECK_INT(BODY->flags, PLAYER_ON_LAND);
    }
}

TEST(walking_she_leaves_her_path_as_she_leaves_the_walk)
{
    static const struct {
        int flags, jump;
        Bool stick, back;
        Float speed;
        int mode, action;
        const char *log;
    } cases[] = {
        {0, 1, TRUE, TRUE, 5.0F, TIKAL_FALL, ACTION_FALL, ""},
        {1, 1, TRUE, TRUE, 5.0F, TIKAL_JUMP, ACTION_JUMP, "sound 17;"},
        {1, 0, FALSE, TRUE, 0.0F, TIKAL_STAND, ACTION_STAND, ""},
        {1, 0, TRUE, TRUE, 2.0F, TIKAL_STOP, ACTION_SKID, "sound 18;"},
        {1, 0, FALSE, FALSE, 0.1F, TIKAL_WALK, ACTION_RUN, ""},
        {1, 0, TRUE, TRUE, 1.9F, TIKAL_WALK, ACTION_RUN, ""},
        {1, 0, TRUE, FALSE, 5.0F, TIKAL_WALK, ACTION_RUN, ""},
    };
    int i;

    for (i = 0; i < 7; i++) {
        begin(TIKAL_WALK, ACTION_RUN);
        BODY->flags = (Sint16)(cases[i].flags | PLAYER_ON_PATH);
        jump = cases[i].jump;
        stick = cases[i].stick;
        back = cases[i].back;
        record.speed.x = cases[i].speed;
        choose();
        CHECK_INT(BODY->mode, cases[i].mode);
        CHECK_INT(record.anim.action, cases[i].action);
        CHECK_INT((BODY->flags & PLAYER_ON_PATH) != 0,
                  cases[i].mode == TIKAL_WALK);
        CHECK_LOG(cases[i].log);
    }
}

TEST(landing_she_skids_stops_or_walks)
{
    static const struct {
        Bool stick, back;
        Float speed;
        int mode, action;
        Bool tilts;
    } cases[] = {{TRUE, TRUE, 0.1F, TIKAL_STOP, ACTION_SKID, FALSE},
                 {FALSE, TRUE, 0.0F, TIKAL_STAND, ACTION_LAND, TRUE},
                 {FALSE, FALSE, 0.0F, TIKAL_STAND, ACTION_LAND, TRUE},
                 {TRUE, FALSE, 2.1F, TIKAL_WALK, ACTION_RUN, TRUE},
                 {FALSE, FALSE, 2.0F, TIKAL_WALK, ACTION_WALK, TRUE}};
    int i, k;

    for (k = 0; k < 4; k++) {
        for (i = 0; i < 5; i++) {
            begin(k & 1 ? TIKAL_JUMP : TIKAL_FALL, ACTION_JUMP);
            PLAYER_VARS(BODY)->player = (Sint8)(k >> 1);
            stick = cases[i].stick;
            back = cases[i].back;
            record.speed.x = cases[i].speed;
            MOTION->aim.x = 0x300;
            MOTION->aim.z = 0x400;
            choose();
            CHECK_INT(BODY->mode, cases[i].mode);
            CHECK_INT(record.anim.action, cases[i].action);
            CHECK_INT(BODY->ang.x, cases[i].tilts ? 0x300 : 0);
            CHECK_INT(BODY->ang.z, cases[i].tilts ? 0x400 : 0);
            /* only player 0's landing sounds */
            CHECK_LOG(k >> 1 ? "" : "sound 33;");
        }
    }
}

TEST(in_a_jump_she_holds_on_or_drops)
{
    begin(TIKAL_JUMP, ACTION_JUMP);
    BODY->flags = 0;
    record.speed.y = 1.0F;
    choose();
    CHECK_FLOAT(record.speed.y, 1.0F);
    holds = TRUE;
    choose();
    CHECK_FLOAT(record.speed.y, 1.4F);
    record.action_speed = 3.0F;
    pad_records[1].press = PDD_DGT_TB;
    choose();
    CHECK_FLOAT(record.speed.y, 1.4F);
    CHECK_INT(BODY->mode, TIKAL_FALL);
    CHECK_INT(record.anim.action, ACTION_FALL);
    CHECK_FLOAT(record.action_speed, 0.0F);
    CHECK_LOG("still;");
}

TEST(a_spring_and_a_launch_fall_past_their_top)
{
    static const int modes[2] = {TIKAL_SPRING, TIKAL_LAUNCH};
    int i;

    for (i = 0; i < 2; i++) {
        begin(modes[i], ACTION_JUMP);
        MOTION->speed.y = 0.1F;
        choose();
        CHECK_INT(BODY->mode, modes[i]);
        MOTION->speed.y = 0.0F;
        choose();
        CHECK_INT(BODY->mode, TIKAL_FALL);
        CHECK_INT(record.anim.action, ACTION_FALL_START);
    }
}

TEST(a_skid_ends_in_a_turn_or_a_stand)
{
    static const struct {
        int action;
        Bool back;
        Float speed;
        int mode, action_after;
    } cases[] = {{ACTION_SKID, TRUE, 0.1F, TIKAL_STOP, ACTION_SKID},
                 {ACTION_SKID, FALSE, 0.0F, TIKAL_STOP, ACTION_SKID},
                 {ACTION_SKID, TRUE, 0.0F, TIKAL_WALK, ACTION_TURN},
                 {ACTION_STAND, FALSE, 0.0F, TIKAL_STAND, ACTION_STAND},
                 {ACTION_LAND, TRUE, 1.0F, TIKAL_STAND, ACTION_STAND}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(TIKAL_STOP, cases[i].action);
        back = cases[i].back;
        record.speed.x = cases[i].speed;
        choose();
        CHECK_INT(BODY->mode, cases[i].mode);
        CHECK_INT(record.anim.action, cases[i].action_after);
        CHECK_INT(BODY->ang.y, cases[i].mode == TIKAL_WALK ? 0x5000 : 0);
    }
    begin(TIKAL_STOP, ACTION_SKID);
    jump = 1;
    choose();
    CHECK_INT(BODY->mode, TIKAL_JUMP);
    begin(TIKAL_STOP, ACTION_SKID);
    BODY->flags = 0;
    choose();
    CHECK_INT(BODY->mode, TIKAL_FALL);
}

TEST(her_walk_and_run_go_by_her_speed)
{
    static const struct {
        int action;
        Float speed, slip;
        int after;
        Float pace;
    } cases[] = {{ACTION_WALK, 2.0F, 0.0F, ACTION_WALK, 2.0F},
                 {ACTION_WALK, 2.1F, 0.0F, ACTION_RUN, 2.1F},
                 {ACTION_RUN, 1.0F, 0.2F, ACTION_WALK, 5.0F},
                 {ACTION_WALK, 1.0F, 0.25F, ACTION_RUN, 6.0F},
                 {ACTION_TURN, 9.0F, 0.0F, ACTION_TURN, 0.5F}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(TIKAL_WALK, cases[i].action);
        record.speed.x = cases[i].speed;
        record.action_speed = 0.5F;
        MOTION->slip = cases[i].slip;
        tikal_set_walk_action(BODY, MOTION, &record);
        CHECK_INT(record.anim.action, cases[i].after);
        CHECK_FLOAT(record.action_speed, cases[i].pace);
    }
}

/* ---- the requests and events
 * ---------------------------------------------------------------- */

TEST(she_takes_the_mode_a_request_asks_for)
{
    static const struct {
        int request, mode, action;
        const char *log;
        Bool level; /* it stands her upright */
    } cases[] = {
        {PLAYER_MODE_SPRING, TIKAL_SPRING, ACTION_JUMP, "", FALSE},
        {PLAYER_MODE_BOUNCE_1, TIKAL_SPRING, ACTION_JUMP, "", FALSE},
        {PLAYER_MODE_BOUNCE_2, TIKAL_SPRING, ACTION_JUMP, "", FALSE},
        {PLAYER_MODE_BOUNCE_3, TIKAL_SPRING, ACTION_JUMP, "", FALSE},
        {PLAYER_MODE_LAUNCH, TIKAL_LAUNCH, ACTION_JUMP, "", FALSE},
        {PLAYER_MODE_FLING, TIKAL_LAUNCH, ACTION_JUMP, "", FALSE},
        {PLAYER_MODE_UPDRAFT, TIKAL_LAUNCH, ACTION_JUMP, "", FALSE},
        {PLAYER_MODE_STILL, TIKAL_POSE, ACTION_STAND, "stop;", TRUE},
        {PLAYER_MODE_GET_ON, TIKAL_POSE, ACTION_FALL, "stop;", TRUE},
        {PLAYER_MODE_SQUASH_2, TIKAL_POSE, ACTION_STAND, "stop;", TRUE},
        {PLAYER_MODE_SQUASH_3, TIKAL_POSE, ACTION_STAND, "stop;", TRUE},
        {PLAYER_MODE_RESET, TIKAL_STAND, ACTION_STAND, "", FALSE},
        {PLAYER_MODE_DOWN, TIKAL_DOWN, ACTION_FALL, "sound 23;", FALSE},
    };
    int i;

    for (i = 0; i < 13; i++) {
        begin(TIKAL_WALK, ACTION_RUN);
        BODY->flags = PLAYER_ON_LAND | PLAYER_ON_PATH | PLAYER_REQUEST;
        BODY->submode = (Sint8)cases[i].request;
        BODY->ang.x = BODY->ang.z = 0x100;
        CHECK(tikal_try_request(BODY, MOTION, &record));
        CHECK_INT(BODY->mode, cases[i].mode);
        CHECK_INT(record.anim.action, cases[i].action);
        CHECK_INT(BODY->flags, PLAYER_ON_LAND | PLAYER_REQUEST);
        CHECK_INT(BODY->ang.x, cases[i].level ? 0 : 0x100);
        CHECK_INT(BODY->ang.z, cases[i].level ? 0 : 0x100);
        CHECK_LOG(cases[i].log);
    }
}

TEST(she_ignores_other_requests)
{
    begin(TIKAL_WALK, ACTION_RUN);
    BODY->submode = PLAYER_MODE_SPRING; /* without the request's flag */
    CHECK(!tikal_try_request(BODY, MOTION, &record));
    CHECK_INT(BODY->mode, TIKAL_WALK);
    BODY->flags |= PLAYER_REQUEST;
    BODY->submode = PLAYER_MODE_HANG;
    CHECK(!tikal_try_request(BODY, MOTION, &record));
    CHECK_INT(BODY->mode, TIKAL_WALK);
}

TEST(she_joins_a_path_walking_or_fast)
{
    static const struct {
        int mode;
        Float speed;
        Bool joins;
    } cases[] = {{TIKAL_WALK, 0.0F, TRUE},
                 {TIKAL_JUMP, 3.0F, FALSE},
                 {TIKAL_JUMP, 3.1F, TRUE}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(cases[i].mode, ACTION_RUN);
        BODY->flags |= PLAYER_REQUEST;
        BODY->submode = PLAYER_MODE_JOIN_PATH;
        record.speed.x = cases[i].speed;
        CHECK(!tikal_try_request(BODY, MOTION, &record));
        CHECK_INT(BODY->mode, cases[i].mode);
        CHECK_INT((BODY->flags & PLAYER_ON_PATH) != 0, cases[i].joins);
    }
}

TEST(only_down_or_editing_she_ignores_an_events_paths)
{
    int mode;

    for (mode = TIKAL_STAND; mode <= TIKAL_EDIT; mode++) {
        begin(mode, ACTION_SKID);
        event.paths = (struct event_path_entry *)&running;
        choose();
        /* TIKAL_EVENT itself stays while the paths last */
        CHECK_INT(BODY->mode, mode == TIKAL_DOWN || mode == TIKAL_EDIT
                                  ? mode
                                  : TIKAL_EVENT);
    }
}

TEST(her_events_paths_end_standing)
{
    begin(TIKAL_WALK, ACTION_RUN);
    event.paths = (struct event_path_entry *)&running;
    BODY->flags |= PLAYER_ON_PATH;
    choose();
    CHECK_INT(BODY->mode, TIKAL_EVENT);
    CHECK_INT(BODY->flags, PLAYER_ON_LAND);
    choose();
    CHECK_INT(BODY->mode, TIKAL_EVENT);
    event.paths = NULL;
    MOTION->aim.x = 0x10;
    MOTION->aim.z = 0x20;
    choose();
    CHECK_INT(BODY->mode, TIKAL_STAND);
    CHECK_INT(record.anim.action, ACTION_STAND);
    CHECK_INT(BODY->ang.x, 0x10);
    CHECK_INT(BODY->ang.z, 0x20);
}

TEST(an_events_action_drives_or_turns_her)
{
    static const struct {
        int action;
        Bool follows, driven;
        const char *log;
    } cases[] = {{EVENT_ACTION_DONE, TRUE, TRUE, ""},
                 {EVENT_ACTION_RUN, TRUE, TRUE, ""},
                 {EVENT_ACTION_MOVE, TRUE, TRUE, ""},
                 {EVENT_ACTION_PUSH, TRUE, TRUE, ""},
                 {EVENT_ACTION_TURN_BY, TRUE, FALSE, "heading 1 5f00;"},
                 {EVENT_ACTION_TURN_TO, TRUE, FALSE, "heading 1 2000;"},
                 {99, FALSE, FALSE, ""}};
    int i;

    for (i = 0; i < 7; i++) {
        begin(TIKAL_STAND, ACTION_STAND);
        event.action = (Uint8)cases[i].action;
        event.move.ang.y = 0x2000;
        BODY->ang.y = 0x100;
        CHECK_INT(tikal_follow_event(BODY, MOTION, &record), cases[i].follows);
        CHECK_INT((BODY->flags & PLAYER_EVENT_DRIVEN) != 0, cases[i].driven);
        CHECK_LOG(cases[i].log);
        /* and it comes before a path or a request */
        event.paths = (struct event_path_entry *)&running;
        CHECK(!tikal_try_request(BODY, MOTION, &record));
        CHECK_INT(BODY->mode, TIKAL_STAND);
    }
    BODY->flags |= PLAYER_EVENT_DRIVEN;
    tikal_follow_event(BODY, MOTION, &record);
    CHECK(!(BODY->flags & PLAYER_EVENT_DRIVEN));
}

/* ---- the edit mode
 * ----------------------------------------------------------------------------
 */

TEST(the_stick_flies_her_by_the_cameras_heading)
{
    static const struct {
        int x, y, heading;
        Float dx, dz;
    } cases[] = {{127, 0, 0, 5.0F, 0.0F},   {0, 127, 0, 0.0F, 5.0F},
                 {-13, 0, 0, -5.0F, 0.0F},  {12, 12, 0, 0.0F, 0.0F},
                 {-12, -12, 0, 0.0F, 0.0F}, {127, 0, 0x4000, 0.0F, -5.0F}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(TIKAL_EDIT, ACTION_STAND);
        pad_records[1].x1 = (Sint16)cases[i].x;
        pad_records[1].y1 = (Sint16)cases[i].y;
        view.ang.y = cases[i].heading;
        tikal_edit(BODY, MOTION, &record);
        CHECK_NEAR(BODY->pos.x, cases[i].dx, 1e-2F);
        CHECK_NEAR(BODY->pos.z, cases[i].dz, 1e-2F);
        CHECK_FLOAT(BODY->pos.y, 0.0F);
    }
}

TEST(with_x_held_the_stick_lifts_her)
{
    static const struct {
        int x, y;
        Float dy;
    } cases[] = {{0, 127, -5.0F}, {0, -13, 5.0F}, {0, 12, 0.0F},
                 {0, -12, 0.0F},  {127, 0, 0.0F}, {127, 1, -5.0F},
                 {-127, -1, 5.0F}};
    int i;

    for (i = 0; i < 7; i++) {
        begin(TIKAL_EDIT, ACTION_STAND);
        pad_records[1].on = PDD_DGT_TX;
        pad_records[1].x1 = (Sint16)cases[i].x;
        pad_records[1].y1 = (Sint16)cases[i].y;
        tikal_edit(BODY, MOTION, &record);
        CHECK_NEAR(BODY->pos.y, cases[i].dy, 1e-4F);
        CHECK_FLOAT(BODY->pos.x, 0.0F);
        CHECK_FLOAT(BODY->pos.z, 0.0F);
    }
}

TEST(b_places_her_and_a_leaves_the_edit_mode)
{
    begin(TIKAL_EDIT, ACTION_STAND);
    pad_records[1].press = PDD_DGT_TB;
    tikal_edit(BODY, MOTION, &record);
    CHECK_LOG("place;");
    choose();
    CHECK_INT(BODY->mode, TIKAL_EDIT);
    pad_records[1].press = PDD_DGT_TA;
    choose();
    CHECK_INT(BODY->mode, TIKAL_WALK);
    CHECK_INT(record.anim.action, ACTION_WALK);
}

/* ---- her draw
 * ---------------------------------------------------------------------------------
 */

TEST(she_draws_her_action_her_blend_or_her_events_motions)
{
    begin(TIKAL_STAND, ACTION_RUN);
    record.anim.frame = 3.5F;
    children[0].shapes[0].center.x = 1.0F;
    children[0].shapes[0].center.y = 2.0F;
    tikal_draw(TIKAL);
    CHECK_LOG("save;restore;");
    CHECK_PTR(drawn, &acts[ACTION_RUN]);
    CHECK_FLOAT(drawn_at.x, 1.0F);
    CHECK_FLOAT(drawn_at.y, 2.0F);
    CHECK_NEAR(drawn_ahead.x, 0.0F, 1e-4F); /* she faces -x at 0 */
    BODY->ang.y = 0x8000;
    tikal_draw(TIKAL);
    CHECK_NEAR(drawn_ahead.x, 2.0F, 1e-4F);
    record.anim.state = PLAYER_ANIM_BLENDING;
    tikal_draw(TIKAL);
    CHECK_PTR(drawn, &blend);
    fight_log[0] = 0;
    drawn = NULL;
    event.motions = (struct event_motion *)&playing;
    tikal_draw(TIKAL);
    CHECK_PTR(drawn, NULL);
    CHECK_LOG("save;motions;restore;");
}

TEST(she_blinks_as_her_timer_runs)
{
    int i;

    begin(TIKAL_STAND, ACTION_STAND);
    for (i = 0; i < 4; i++) {
        drawn = NULL;
        TASK_TIMER(BODY) = (Uint16)i;
        tikal_draw(TIKAL);
        CHECK_INT(drawn != NULL, !(i & 1));
    }
}

/* ---- her mouth, head and eyes
 * -------------------------------------------------------------------- */

TEST(her_mouths_task_waits_for_room)
{
    struct player_mouth *mouth;
    struct task *task;

    begin(TIKAL_STAND, ACTION_STAND);
    task = task_create(TASK_WORK, 3, tikal_mouth_start);
    no_memory = TRUE;
    task->step(task);
    CHECK_PTR(task->step, tikal_mouth_start);
    no_memory = FALSE;
    task->step(task);
    CHECK_PTR(task->step, player_mouth_step);
    CHECK_PTR(task->destructor, player_mouth_destroy);
    mouth = (struct player_mouth *)task->motion;
    CHECK_PTR(mouth->face, &tikal_mouth);
    CHECK_PTR(mouth->mouth, &tikal_head);
    CHECK_PTR(mouth->blend, &tikal_head_blend);
    CHECK_PTR(mouth->shapes, &tikal_mouth_shapes);
}

static NJS_OBJECT head, eye0, eye1;
static NJS_OBJECT *look_nodes[3] = {&head, &eye0, &eye1};

#define LOOKER (&children[1].task)
#define LOOK PLAYER_LOOK(LOOKER)

static void begin_look(void)
{
    begin(TIKAL_STAND, ACTION_STAND);
    CHECK(tikal_look_create(1, look_nodes));
    player_work[1] = BODY;
    player_motion[1] = MOTION;
    head.ang[1] = 0x11;
    eye0.ang[2] = 0x22;
    eye1.ang[0] = 0x33;
    LOOKER->step(LOOKER);
    children[0].shapes[0].center.y = 5.0F;
}

TEST(without_room_she_has_no_look)
{
    begin(TIKAL_STAND, ACTION_STAND);
    no_tasks = TRUE;
    CHECK(!tikal_look_create(1, look_nodes));
    CHECK_INT(killed, 0);
    no_tasks = FALSE;
    no_room = 1;
    CHECK(!tikal_look_create(1, look_nodes));
    CHECK_INT(killed, 1);
}

TEST(her_look_starts_from_the_nodes_and_puts_them_back)
{
    begin_look();
    CHECK_INT(CHILD(1)->mode, LOOK_AHEAD);
    CHECK_PTR(LOOK->look.head, &head);
    CHECK_PTR(LOOK->look.eye0, &eye0);
    CHECK_PTR(LOOK->look.eye1, &eye1);
    CHECK_INT(LOOK->look.head_max_y, 0x2000);
    CHECK_INT(LOOK->look.head_min_y, -0x2000);
    CHECK_INT(LOOK->look.head_max_z, 0x400);
    CHECK_INT(LOOK->look.head_min_z, -0x1800);
    CHECK_INT(LOOK->look.eye0_max_y, 0x200);
    CHECK_INT(LOOK->look.eye0_min_y, -0x1b00);
    CHECK_INT(LOOK->look.eye1_max_y, 0x1b00);
    CHECK_INT(LOOK->look.eye1_min_y, -0x200);
    CHECK_INT(LOOK->look.eye0_max_z, 0x800);
    CHECK_INT(LOOK->look.eyes_min_z, -0xd00);
    CHECK_LOG("");
    head.ang[1] = eye0.ang[2] = eye1.ang[0] = 0x999;
    LOOKER->destructor(LOOKER);
    CHECK_INT(head.ang[1], 0x11);
    CHECK_INT(eye0.ang[2], 0x22);
    CHECK_INT(eye1.ang[0], 0x33);
}

TEST(ahead_her_head_turns_the_way_she_aims)
{
    begin_look();
    BODY->ang.y = 0xf000;
    MOTION->aim.y = 0x1000;
    LOOKER->step(LOOKER);
    CHECK_LOG("head;eyes;");
    CHECK_INT(LOOK->look.head_aim_y, -0x2000);
    CHECK_INT(LOOK->look.head_aim_z, 0);
    CHECK_INT(eyes.eyes_aim_y, 0);
    CHECK_INT(eyes.eyes_aim_z, 0);
}

TEST(with_z_held_she_looks_at_the_camera)
{
    begin_look();
    pad_records[1].on = PDD_DGT_TZ;
    view.pos.x = 10.0F;
    view.pos.y = 25.0F;
    seen_y = 0x800;
    seen_z = 0x600;
    LOOKER->step(LOOKER);
    CHECK_INT(CHILD(1)->mode, LOOK_CAMERA);
    CHECK_FLOAT(dir.x, 10.0F);
    CHECK_FLOAT(dir.y, 20.0F); /* from her middle */
    CHECK_FLOAT(facing.z, 7.0F);
    CHECK_INT(LOOK->look.head_aim_y, -0x800);
    CHECK_INT(LOOK->look.head_aim_z, 0x600);
    CHECK_INT(eyes.eyes_aim_y, 0x400); /* the rest of the way */
    CHECK_INT(eyes.eyes_aim_z, 0x300);
    pad_records[1].on = 0;
    LOOKER->step(LOOKER);
    CHECK_INT(CHILD(1)->mode, LOOK_AHEAD);
}

TEST(an_event_points_her_look)
{
    struct task other;
    struct task_work other_body;

    begin_look();
    pad_records[1].on = PDD_DGT_TZ; /* it comes before the camera */
    event.look = EVENT_LOOK_ANGLES;
    event.look_ang.y = 0x100;
    event.look_ang.z = 0x80;
    LOOKER->step(LOOKER);
    CHECK_INT(CHILD(1)->mode, LOOK_EVENT);
    CHECK_INT(LOOK->look.head_aim_y, -0x100);
    CHECK_INT(LOOK->look.head_aim_z, 0x80);
    CHECK_INT(eyes.eyes_aim_y, 0x80);
    CHECK_INT(eyes.eyes_aim_z, 0x40);
    event.look = EVENT_LOOK_POINT;
    event.look_pos.x = 3.0F;
    event.look_pos.y = 9.0F;
    seen_y = 0x900;
    LOOKER->step(LOOKER);
    CHECK_FLOAT(dir.x, 3.0F);
    CHECK_FLOAT(dir.y, 4.0F);
    CHECK_INT(LOOK->look.head_aim_y, -0x900);
    /* a task, with the point turned by the task */
    memset(&other, 0, sizeof other);
    memset(&other_body, 0, sizeof other_body);
    other.work = &other_body;
    other_body.pos.x = 100.0F;
    other_body.pos.y = 50.0F;
    other_body.ang.y = 0x4000;
    event.look = EVENT_LOOK_TASK;
    event.look_task = &other;
    LOOKER->step(LOOKER);
    CHECK_NEAR(dir.x, 100.0F, 1e-3F);
    CHECK_NEAR(dir.y, 50.0F + 9.0F - 5.0F, 1e-3F);
    CHECK_NEAR(dir.z, -3.0F, 1e-3F);
    event.look = 99;
    LOOKER->step(LOOKER);
    CHECK_INT(LOOK->look.head_aim_y, 0);
}

TEST(a_look_at_a_task_that_is_gone_ends)
{
    struct task other;
    int i;

    memset(&other, 0, sizeof other);
    for (i = 0; i < 2; i++) {
        begin_look();
        event.look = EVENT_LOOK_TASK;
        event.look_task = i == 0 ? NULL : &other;
        LOOKER->step(LOOKER);
        CHECK_INT(event.look, EVENT_LOOK_NONE);
        LOOKER->step(LOOKER);
        CHECK_INT(CHILD(1)->mode, LOOK_AHEAD);
    }
}

TEST(her_look_ends_with_her_player)
{
    begin_look();
    player_work[1] = NULL;
    LOOKER->step(LOOKER);
    CHECK_INT(CHILD(1)->mode, LOOK_END);
    CHECK_INT(killed, 1);
}
