/* modules/adv02/handy_key.c: the stones and statues a player carries */
#include "check.h"

#include "adv02/handy_key.c"

#include "src/object/objects.h"

int lock_flags[CHARACTER_COUNT][KEY_KINDS];
struct lock_slot lock_slots[KEY_KINDS];
NJS_ACTION ice_stone_action;
static NJS_MOTION motion;
static Bool locked[KEY_KINDS];
static Bool in_control;
static int stage = STAGE_MYSTIC_RUINS;
static char **shown;
static int carries;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, 520.0F * 520.0F);
    leave_asks++;
    return leaves;
}

Bool event_in_control(void)
{
    return in_control;
}

Uint16 stage_get_stage_act(void)
{
    return stage << 8;
}

Bool lock_flag(int kind)
{
    return locked[kind];
}

void message_show_timed(char **lines)
{
    shown = lines;
}

void event_flag_set(int flag)
{
    say("set %d;", flag);
}

void event_flag_clear(int flag)
{
    say("clear %d;", flag);
}

void player_set_held_kind(Uint8 player, Sint8 kind)
{
    CHECK_INT(player, 0);
    say("holds %d;", kind);
}

void carry_step_small(struct task *task)
{
    carries++;
}

int debug_print(Int loc, const char *format, ...)
{
    say("%s;", format);
    return 0;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    return 1;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    note_draw(action);
}

static void begin(Float kind)
{
    world_begin();
    players[0].task.step = handy_key_step;
    ice_stone_action.motion = &motion;
    motion.nbFrame = 11;
    WORK->scl.x = kind;
    handy_key_step(SELF);
}

static void step(int steps)
{
    while (steps--) {
        handy_key_step(SELF);
    }
}

/* a player picks it up, then lets it go */
static void carry(void)
{
    WORK->flags |= CARRY_HELD;
    step(3);
    WORK->flags &= ~CARRY_HELD;
}

/* a kind's lock this far off along x */
static void put_lock(int kind, Float x)
{
    static struct unit locks[KEY_KINDS];

    unit_init(&locks[kind]);
    locks[kind].body.work.pos = WORK->pos;
    locks[kind].body.work.pos.x += x;
    lock_slots[kind].lock = &locks[kind].task;
}

TEST(a_key_takes_its_kinds_place)
{
    begin(1.0F);
    CHECK_INT(WORK->mode, HANDY_KEY_RUN);
    CHECK_PTR(key_slots[KEY_WINDY_STONE].key, SELF);
    CHECK_INT(key_slots[KEY_WINDY_STONE].in_lock, FALSE);
    CHECK_FLOAT(WORK->collision->radius, 50.0F);
    CHECK_INT(WORK->collision->count, 2);
    step(1);
    CHECK_INT(carries, 1);
    CHECK(WORK->flags & CARRY_WALLS);
    handy_key_destroy(SELF);
    CHECK_PTR(key_slots[KEY_WINDY_STONE].key, NULL);
}

TEST(a_second_key_of_a_kind_lies_idle)
{
    key_slots[KEY_ICE_STONE].key = &players[1].task;
    begin(0.0F);
    CHECK_INT(WORK->mode, HANDY_KEY_IDLE);
    step(5);
    CHECK_INT(draws, 0);
    CHECK_INT(carries, 0);
    handy_key_destroy(SELF);
    CHECK_PTR(key_slots[KEY_ICE_STONE].key, &players[1].task);
}

TEST(a_key_with_no_lock_for_the_character_lies_idle)
{
    lock_flags[CHARACTER_KNUCKLES][KEY_ICE_STONE] = -1;
    character = CHARACTER_KNUCKLES;
    begin(0.0F);
    CHECK_INT(WORK->mode, HANDY_KEY_IDLE);
}

TEST(a_key_already_in_its_lock_is_only_the_locks)
{
    locked[KEY_ICE_STONE] = TRUE;
    begin(0.0F);
    CHECK_INT(WORK->mode, HANDY_KEY_IDLE);
    WORK->mode = HANDY_KEY_INIT;
    WORK->scl.y = IN_LOCK_SCL_Y;
    step(1);
    CHECK_INT(WORK->mode, HANDY_KEY_RUN);
    CHECK_INT(key_slots[KEY_ICE_STONE].in_lock, TRUE);
    /* it lies still, for good */
    step(2 * LOOSE_STEPS);
    CHECK_INT(carries, 0);
    CHECK_LOG("%s", "");
}

/* the clamp below 0 never holds (a known @bug) */
TEST(its_kind_is_its_scale_held_to_the_kinds)
{
    begin(7.0F);
    CHECK_INT(KIND(WORK), KEY_SILVER_STATUE);
    WORK->mode = HANDY_KEY_INIT;
    WORK->scl.x = -1.0F;
    step(1);
    CHECK_INT(KIND(WORK), KEY_SILVER_STATUE);
}

TEST(a_loose_key_goes_after_half_a_minute)
{
    begin(0.0F);
    step(LOOSE_STEPS - 1);
    CHECK_LOG("%s", "");
    step(1);
    CHECK_LOG("destroy;");
}

TEST(picking_it_up_starts_its_wait_again)
{
    begin(2.0F);
    step(LOOSE_STEPS - 1);
    carry();
    step(1); /* let go */
    world_log[0] = 0;
    step(LOOSE_STEPS - 1);
    CHECK_LOG("%s", "");
    step(1);
    CHECK_LOG("destroy;");
}

TEST(a_pickup_tells_its_name_once)
{
    static const int held[KEY_KINDS] = {1, 2, 7, 8};
    static const int flags[KEY_KINDS] = {49, 48, 0, 0};
    int kind;

    for (kind = 0; kind < KEY_KINDS; kind++) {
        memset(key_slots, 0, sizeof key_slots);
        WORK->mode = HANDY_KEY_INIT;
        begin(kind);
        shown = NULL;
        WORK->flags |= CARRY_HELD;
        step(1);
        CHECK_PTR(shown, key_kinds[kind].lines);
        if (flags[kind]) {
            CHECK_LOG("set %d;holds %d;", flags[kind], held[kind]);
        } else {
            CHECK_LOG("holds %d;", held[kind]);
        }
        shown = NULL;
        step(5);
        CHECK_PTR(shown, NULL);
        CHECK_LOG("%s", "");
        WORK->flags &= ~CARRY_HELD;
        step(1);
        if (flags[kind]) {
            CHECK_LOG("clear %d;holds 0;", flags[kind]);
        } else {
            CHECK_LOG("holds 0;");
        }
    }
}

/* the test for lines elsewhere is of their address (a known @bug) */
TEST(a_pickup_outside_the_ruins_shows_no_line)
{
    stage = STAGE_STATION_SQUARE;
    begin(0.0F);
    WORK->flags |= CARRY_HELD;
    step(1);
    CHECK_PTR(shown, key_kinds[KEY_ICE_STONE].lines_elsewhere);
    CHECK_PTR(shown[0], NULL);
}

TEST(let_go_by_its_lock_it_goes_in)
{
    begin(1.0F);
    put_lock(KEY_WINDY_STONE, 40.0F);
    put_lock(KEY_ICE_STONE, 41.0F);
    carry();
    step(1);
    CHECK_PTR(shown, key_fits_lines);
    CHECK_INT(key_slots[KEY_WINDY_STONE].in_lock, TRUE);
    CHECK_INT(VARS(WORK)->held, FALSE);
}

TEST(let_go_by_anothers_lock_it_doesnt_fit)
{
    begin(1.0F);
    put_lock(KEY_WINDY_STONE, 30.0F);
    put_lock(KEY_ICE_STONE, -29.0F);
    carry();
    step(1);
    CHECK_PTR(shown, key_wrong_lines);
    CHECK_INT(key_slots[KEY_WINDY_STONE].in_lock, FALSE);
}

TEST(let_go_out_of_reach_it_only_lies)
{
    begin(1.0F);
    put_lock(KEY_WINDY_STONE, 40.1F);
    carry();
    shown = NULL;
    step(1);
    CHECK_PTR(shown, NULL);
    CHECK_INT(key_slots[KEY_WINDY_STONE].in_lock, FALSE);
    CHECK_INT(TASK_TIMER(WORK), 0);
}

TEST(a_held_key_never_leaves)
{
    begin(1.0F);
    leaves = TRUE;
    WORK->flags |= CARRY_HELD;
    step(2);
    CHECK_INT(leave_asks, 1);
    CHECK_INT(carries, 2);
    WORK->flags &= ~CARRY_HELD;
    step(1);
    CHECK_INT(carries, 2);
}

TEST(it_ends_with_player_0)
{
    begin(1.0F);
    SELF->step = handy_key_step;
    players[0].task.step = NULL;
    step(1);
    CHECK_PTR(SELF->step, NULL);
    CHECK_INT(carries, 0);
}

TEST(the_stones_turn_and_the_statues_stand)
{
    int i;

    begin(0.0F);
    for (i = 0; i < 200; i++) {
        step(1);
        CHECK(VARS(WORK)->frame >= 0.0F && VARS(WORK)->frame < 10.0F);
    }
    CHECK_PTR(drawn[0].what, &ice_stone_action);
    draws = 0;
    memset(key_slots, 0, sizeof key_slots);
    WORK->mode = HANDY_KEY_INIT;
    WORK->scl.x = 2.0F;
    step(2);
    CHECK_PTR(drawn[0].what, &gold_statue_object);
    CHECK_POPPED();
}

TEST(an_event_holds_it_still)
{
    begin(0.0F);
    in_control = TRUE;
    step(5);
    CHECK_INT(draws, 0);
    CHECK_INT(carries, 0);
}

TEST(the_editor_labels_it_and_says_where_its_place_is_taken)
{
    editing = TRUE;
    begin(0.0F);
    CHECK_PTR(key_slots[KEY_ICE_STONE].key, NULL);
    step(1);
    CHECK_LOG("-> ROTATE Y;-> KIND(0-%%d);");
    CHECK_INT(draws, 1);
    key_slots[KEY_ICE_STONE].key = &players[1].task;
    step(1);
    CHECK_LOG("-> ROTATE Y;-> KIND(0-%%d);DUPLICATED BY ANOTHER!;");
    CHECK_INT(draws, 1);
}
