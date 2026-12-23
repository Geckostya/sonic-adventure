/* src/player/player.c's tests of the player record's life and its
 * questions: the slots, player_init's upgrades and player_free, the step's
 * end with its history and drowning count, the touch, carry and shake of
 * what the player meets, and the stick, jump and wall questions the
 * characters' modes ask */
#include "check.h"

#include "player/player.c"

#include "player_fakes.h"

/* ---- the slots --------------------------------------------------------------
 */

TEST(clearing_the_slots_empties_every_one)
{
    int i;

    reset();
    for (i = 0; i < PLAYER_COUNT; i++) {
        player_tasks[i] = &player_task;
        player_work[i] = &work;
        player_motion[i] = &motion;
        player_records[i] = (struct player *)arena;
    }
    player_clear_slots();
    for (i = 0; i < PLAYER_COUNT; i++) {
        CHECK_PTR(player_tasks[i], NULL);
        CHECK_PTR(player_work[i], NULL);
        CHECK_PTR(player_motion[i], NULL);
        CHECK_PTR(player_records[i], NULL);
    }
}

TEST(the_debug_buttons_count_only_once_debug_is_unlocked)
{
    reset();
    pad_records[1].press = 0x100;
    CHECK_INT(player_debug_pressed(1), FALSE);
    debug_unlocked = TRUE;
    CHECK_INT(player_debug_pressed(1), TRUE);
    CHECK_INT(player_debug_pressed(0), FALSE);
    /* any of them */
    pad_debug_buttons = 0x300;
    pad_records[1].press = 0x200;
    CHECK_INT(player_debug_pressed(1), TRUE);
    pad_records[1].press = 0x400;
    CHECK_INT(player_debug_pressed(1), FALSE);
}

/* ---- init and free
 * ----------------------------------------------------------- */

TEST(an_init_fills_the_slot_and_the_record)
{
    struct player *record;

    reset();
    record = start(1, CHARACTER_KNUCKLES);
    CHECK(record != NULL);
    CHECK_PTR(player_tasks[1], &player_task);
    CHECK_PTR(player_work[1], &work);
    CHECK_PTR(player_motion[1], &motion);
    CHECK_PTR(player_records[1], record);
    CHECK_PTR(player_records[0], NULL);
    /* the character's constants, by value */
    CHECK_INT(memcmp(&record->consts, &character_constants[CHARACTER_KNUCKLES],
                     sizeof record->consts),
              0);
    CHECK_FLOAT(record->consts.top_speed, 2.5F);
    CHECK(record->contact != NULL);
    CHECK_INT(record->anim.state, PLAYER_ANIM_NEW);
    CHECK_INT(record->anim.weld_mode, PLAYER_WELD_MAKE);
    CHECK_PTR(record->anim.speed, &record->speed.x);
    CHECK_PTR(record->anim.pace, &record->action_speed);
    CHECK_FLOAT(record->shadow.scale, record->consts.radius * 0.2F);
    CHECK_FLOAT(motion.gravity, 1.0F);
    CHECK_INT(work.id, PLAYER_ID);
    CHECK_FLOAT(work.scl.x, 1.0F);
    CHECK_FLOAT(work.scl.y, 1.0F);
    CHECK_FLOAT(work.scl.z, 1.0F);
    CHECK_INT(stub_calls("event_alloc"), 1);
    CHECK_INT(stub_calls("player_targets_alloc"), 1);
    /* its bubbles, which keep its slot in their scale's z */
    CHECK_INT(made, 1);
    CHECK(made_steps[0] == bubbles_start);
    CHECK_INT(made_flags[0], TASK_WORK);
    CHECK_INT(made_levels[0], 2);
    CHECK_FLOAT(made_works[0].scl.z, 1.0F);
}

TEST(an_init_keeps_a_work_id_already_set)
{
    reset();
    work.id = 9;
    start(0, CHARACTER_SONIC);
    CHECK_INT(work.id, 9);
}

/* each character's upgrades, from its story's items. Sonic falls through to
 * Tails' items, and E-102 to Big's */
TEST(each_character_takes_the_upgrades_its_items_give)
{
    static const struct {
        int character;
        int flag;
        Sint16 upgrade;
    } items[] = {
        {CHARACTER_SONIC, FLAG_SONIC_LIGHT_SHOES, PLAYER_SONIC_LIGHT_SHOES},
        {CHARACTER_SONIC, FLAG_SONIC_CRYSTAL_RING, PLAYER_SONIC_CRYSTAL_RING},
        {CHARACTER_SONIC, FLAG_SONIC_ANCIENT_LIGHT, PLAYER_SONIC_ANCIENT_LIGHT},
        {CHARACTER_SONIC, FLAG_TAILS_JET_ANKLET, PLAYER_TAILS_JET_ANKLET},
        {CHARACTER_SONIC, FLAG_TAILS_RHYTHM_BROOCH, PLAYER_TAILS_RHYTHM_BROOCH},
        {CHARACTER_SONIC, FLAG_KNUCKLES_SHOVEL_CLAWS, 0},
        {CHARACTER_TAILS, FLAG_TAILS_JET_ANKLET, PLAYER_TAILS_JET_ANKLET},
        {CHARACTER_TAILS, FLAG_TAILS_RHYTHM_BROOCH, PLAYER_TAILS_RHYTHM_BROOCH},
        {CHARACTER_TAILS, FLAG_SONIC_LIGHT_SHOES, 0},
        {CHARACTER_KNUCKLES, FLAG_KNUCKLES_SHOVEL_CLAWS,
         PLAYER_KNUCKLES_SHOVEL_CLAWS},
        {CHARACTER_KNUCKLES, FLAG_KNUCKLES_FIGHTING_GLOVES,
         PLAYER_KNUCKLES_FIGHTING_GLOVES},
        {CHARACTER_KNUCKLES, FLAG_TAILS_JET_ANKLET, 0},
        {CHARACTER_AMY, FLAG_AMY_WARRIOR_FEATHER, PLAYER_AMY_WARRIOR_FEATHER},
        {CHARACTER_AMY, FLAG_AMY_LONG_HAMMER, PLAYER_AMY_LONG_HAMMER},
        {CHARACTER_AMY, FLAG_BIG_LIFE_BELT, 0},
        {CHARACTER_E102, FLAG_E102_BOOSTER, PLAYER_E102_BOOSTER},
        {CHARACTER_E102, FLAG_E102_LASER, PLAYER_E102_LASER},
        {CHARACTER_E102, FLAG_BIG_LIFE_BELT, PLAYER_BIG_LIFE_BELT},
        {CHARACTER_E102, FLAG_BIG_POWER_ROD, PLAYER_BIG_POWER_ROD},
        {CHARACTER_E102, FLAG_AMY_LONG_HAMMER, 0},
        {CHARACTER_BIG, FLAG_BIG_LIFE_BELT, PLAYER_BIG_LIFE_BELT},
        {CHARACTER_BIG, FLAG_BIG_POWER_ROD, PLAYER_BIG_POWER_ROD},
        {CHARACTER_BIG, FLAG_E102_LASER, 0},
        {CHARACTER_EGGMAN, FLAG_SONIC_LIGHT_SHOES, 0},
        {CHARACTER_TIKAL, FLAG_SONIC_LIGHT_SHOES, 0},
        {CHARACTER_TIKAL, FLAG_TAILS_JET_ANKLET, 0},
    };
    size_t i;

    for (i = 0; i < sizeof items / sizeof items[0]; i++) {
        struct player *record;

        reset();
        story_flags[items[i].flag] = TRUE;
        record = start(0, items[i].character);
        CHECK_INT(record->upgrades, items[i].upgrade);
    }
    /* all at once */
    reset();
    memset(story_flags, 1, sizeof story_flags);
    CHECK_INT(start(0, CHARACTER_SONIC)->upgrades, 0x1f);
    reset();
    memset(story_flags, 1, sizeof story_flags);
    CHECK_INT(start(0, CHARACTER_E102)->upgrades, 0x1e00);
    reset();
    memset(story_flags, 1, sizeof story_flags);
    CHECK_INT(start(0, CHARACTER_EGGMAN)->upgrades, 0);
}

TEST(an_init_starts_still)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_AMY);
    CHECK_FLOAT(record->speed.x, 0.0F);
    CHECK_FLOAT(record->speed.y, 0.0F);
    CHECK_FLOAT(record->speed.z, 0.0F);
    CHECK_FLOAT(record->consts.top_speed, 0.05F);
}

TEST(a_free_empties_the_slot_and_gives_the_records_back)
{
    struct player *record;
    struct polygon_ball *contact;

    reset();
    record = start(2, CHARACTER_TAILS);
    contact = record->contact;
    player_free(2);
    CHECK_PTR(player_tasks[2], NULL);
    CHECK_PTR(player_work[2], NULL);
    CHECK_PTR(player_motion[2], NULL);
    CHECK_PTR(player_records[2], NULL);
    CHECK(was_freed(contact));
    CHECK(was_freed(record));
    CHECK_PTR(record->contact, NULL);
    CHECK_PTR(motion.record, NULL);
    CHECK_INT(record->anim.state, PLAYER_ANIM_FREE);
    CHECK_INT(record->anim.weld_mode, PLAYER_WELD_FREE);
    CHECK_INT(stub_calls("player_targets_free"), 1);
    CHECK_INT(frees, 2);
}

TEST(a_free_without_a_contact_or_a_motion_record_frees_neither)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_SONIC);
    heap_free(record->contact);
    record->contact = NULL;
    frees = 0;
    player_free(0);
    CHECK_INT(frees, 1);
    CHECK(was_freed(record));
    reset();
    record = start(0, CHARACTER_SONIC);
    motion.record = NULL;
    frees = 0;
    player_free(0);
    CHECK_INT(frees, 1);
    CHECK(was_freed(record->contact) || record->contact == NULL);
    CHECK(!was_freed(record));
}

/* ---- the step's end
 * ---------------------------------------------------------- */

TEST(a_steps_end_clears_what_the_step_used)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_SONIC);
    work.flags = (Sint16)(PLAYER_REQUEST | COLLISION_TOUCHED | PLAYER_BALL |
                          PLAYER_ON_LAND);
    motion.accel.x = motion.accel.y = motion.accel.z = 1.0F;
    record->nudge.x = record->nudge.y = record->nudge.z = 2.0F;
    record->accel.x = record->accel.y = record->accel.z = 3.0F;
    record->speed.x = 4.0F;
    motion.speed.x = 5.0F;
    motion.slip = 6.0F;
    record->target_count = 5;
    player_finish_step(&work, &motion, record);
    CHECK_INT(work.flags, PLAYER_BALL | PLAYER_ON_LAND);
    CHECK_FLOAT(motion.accel.x, 0.0F);
    CHECK_FLOAT(motion.accel.y, 0.0F);
    CHECK_FLOAT(motion.accel.z, 0.0F);
    CHECK_FLOAT(record->nudge.x, 0.0F);
    CHECK_FLOAT(record->nudge.y, 0.0F);
    CHECK_FLOAT(record->nudge.z, 0.0F);
    CHECK_FLOAT(record->accel.x, 0.0F);
    CHECK_FLOAT(record->accel.y, 0.0F);
    CHECK_FLOAT(record->accel.z, 0.0F);
    CHECK_FLOAT(motion.slip, 0.0F);
    CHECK_INT(record->target_count, 0);
    /* the speeds stay */
    CHECK_FLOAT(record->speed.x, 4.0F);
    CHECK_FLOAT(motion.speed.x, 5.0F);
}

TEST(a_launch_counts_down_to_0_and_no_further)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_SONIC);
    record->launch_steps = 2;
    player_finish_step(&work, &motion, record);
    CHECK_INT(record->launch_steps, 1);
    player_finish_step(&work, &motion, record);
    CHECK_INT(record->launch_steps, 0);
    player_finish_step(&work, &motion, record);
    CHECK_INT(record->launch_steps, 0);
    record->launch_steps = -3;
    player_finish_step(&work, &motion, record);
    CHECK_INT(record->launch_steps, 0);
}

/* the history keeps each step's place and angles, the newest at the index
 * it moves to, wrapping after 256 */
TEST(a_steps_end_notes_the_place_in_the_history)
{
    struct player *record;
    int i;

    reset();
    record = start(1, CHARACTER_TAILS);
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    work.ang.x = 0x100;
    work.ang.y = 0x200;
    work.ang.z = 0x300;
    player_finish_step(&work, &motion, record);
    CHECK_INT(player_history_index[1], 1);
    CHECK_INT(player_history_index[0], 0);
    CHECK_FLOAT(player_history_pos[1][1].x, 1.0F);
    CHECK_FLOAT(player_history_pos[1][1].y, 2.0F);
    CHECK_FLOAT(player_history_pos[1][1].z, 3.0F);
    CHECK_FLOAT(player_history_pos[1][0].x, 0.0F);
    CHECK_INT(player_history_ang[1][1][0], 0x100);
    CHECK_INT(player_history_ang[1][1][1], 0x200);
    CHECK_INT(player_history_ang[1][1][2], 0x300);
    for (i = 0; i < 255; i++) {
        work.pos.x = (Float)(i + 2);
        player_finish_step(&work, &motion, record);
    }
    CHECK_INT(player_history_index[1], 0);
    CHECK_FLOAT(player_history_pos[0][1].x, 256.0F);
    CHECK_FLOAT(player_history_pos[255][1].x, 255.0F);
}

/* under liquid, the eyes count the steps they spend below its surface; at
 * PLAYER_DROWN_STEPS a drown task starts for the slot */
TEST(eyes_under_liquid_count_toward_drowning)
{
    struct player *record;

    reset();
    record = start(1, CHARACTER_SONIC);
    work.pos.y = 10.0F;
    record->shadow.last_above_flags = WORLD_WATER;
    /* the eyes are at 10 plus the eye height */
    record->shadow.above = 10.0F + record->consts.eye_height;
    player_finish_step(&work, &motion, record);
    CHECK_INT(record->underwater_steps, 1);
    record->underwater_steps = PLAYER_DROWN_STEPS - 1;
    made = 0;
    player_finish_step(&work, &motion, record);
    CHECK_INT(record->underwater_steps, PLAYER_DROWN_STEPS);
    CHECK_INT(made, 1);
    CHECK(made_steps[0] == player_drown_step);
    CHECK_INT(made_flags[0], TASK_EXTRA);
    CHECK_INT(((struct drown *)made_tasks[0].extra)->player, 1);
    /* only at the count itself */
    player_finish_step(&work, &motion, record);
    CHECK_INT(record->underwater_steps, PLAYER_DROWN_STEPS + 1);
    CHECK_INT(made, 1);
    /* a task that can't be made is let go */
    record->underwater_steps = PLAYER_DROWN_STEPS - 1;
    tasks_refused = TRUE;
    player_finish_step(&work, &motion, record);
    CHECK_INT(record->underwater_steps, PLAYER_DROWN_STEPS);
}

TEST(the_eyes_follow_the_players_turn)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_SONIC);
    record->shadow.last_above_flags = WORLD_WATER;
    /* upside down, the eyes are below the feet */
    work.ang.x = (Angle)0x8000;
    record->shadow.above = -record->consts.eye_height + 0.01F;
    player_finish_step(&work, &motion, record);
    CHECK_INT(record->underwater_steps, 1);
    record->shadow.above = -record->consts.eye_height - 0.01F;
    player_finish_step(&work, &motion, record);
#ifdef SA_US
    CHECK_INT(record->underwater_steps, 0);
#else
    CHECK_INT(record->underwater_steps, 1);
#endif
}

/* the eyes above the surface: the Japanese release keeps the count, the US
 * one starts it again. out of liquid, both start it again */
TEST(eyes_above_the_liquid_or_out_of_it_stop_the_count)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_SONIC);
    record->shadow.last_above_flags = WORLD_THICK_LIQUID;
    record->shadow.above = record->consts.eye_height - 0.01F;
    record->underwater_steps = 40;
    player_finish_step(&work, &motion, record);
#ifdef SA_US
    CHECK_INT(record->underwater_steps, 0);
#else
    CHECK_INT(record->underwater_steps, 40);
#endif
    record->underwater_steps = 40;
    record->shadow.last_above_flags = WORLD_SOLID;
    record->shadow.above = 100.0F;
#ifdef SA_US
    us_player_flag_8c1bdfe0 = TRUE;
#endif
    player_finish_step(&work, &motion, record);
    CHECK_INT(record->underwater_steps, 0);
#ifdef SA_US
    CHECK_INT(us_player_flag_8c1bdfe0, FALSE);
#endif
}

/* ---- what the player touches
 * --------------------------------------------------- */

static struct task other_task;
static struct task_work other_work;
static struct task_motion other_motion;
static struct collision_work other_collision;

/* the player touched another task's record, at its side */
static void touch(Uint8 id, Sint16 flags)
{
    memset(&other_task, 0, sizeof other_task);
    memset(&other_work, 0, sizeof other_work);
    memset(&other_motion, 0, sizeof other_motion);
    memset(&other_collision, 0, sizeof other_collision);
    other_task.work = &other_work;
    other_task.motion = &other_motion;
    other_work.id = id;
    other_work.flags = flags;
    other_work.collision = &other_collision;
    other_collision.owner = &other_task;
    collision.flags = COLLISION_HIT | COLLISION_HIT_SIDE;
    collision.hit = &other_collision;
}

TEST(the_action_button_names_what_the_side_touches)
{
    reset();
    start(1, CHARACTER_KNUCKLES);
    touch(42, 0);
    CHECK_INT(player_action_touch_id(&work), 0);
    pad_records[1].press = 0x4;
    CHECK_INT(player_action_touch_id(&work), 42);
    pad_action_buttons = 0xc;
    pad_records[1].press = 0x8;
    CHECK_INT(player_action_touch_id(&work), 42);
    /* not hurt, at a side, and with a record touched */
    work.flags = PLAYER_HURT;
    CHECK_INT(player_action_touch_id(&work), 0);
    work.flags = 0;
    collision.flags = COLLISION_HIT;
    CHECK_INT(player_action_touch_id(&work), 0);
    collision.flags = COLLISION_HIT_SIDE;
    CHECK_INT(player_action_touch_id(&work), 0);
    collision.flags = COLLISION_HIT | COLLISION_HIT_SIDE;
    collision.hit = NULL;
    CHECK_INT(player_action_touch_id(&work), 0);
    /* another slot's buttons don't count */
    collision.hit = &other_collision;
    pad_records[1].press = 0;
    pad_records[0].press = 0x8;
    CHECK_INT(player_action_touch_id(&work), 0);
}

/* what each character can do with each kind it touches */
TEST(each_character_can_carry_push_or_shake_each_kind)
{
    static const struct {
        int character;
        Uint8 kind;
        int flags;
    } cases[] = {
        {CHARACTER_SONIC, CARRY_KIND_SMALL, PLAYER_CAN_CARRY},
        {CHARACTER_SONIC, CARRY_KIND_MEDIUM, PLAYER_CAN_PUSH},
        {CHARACTER_SONIC, CARRY_KIND_LARGE, 0},
        {CHARACTER_SONIC, CARRY_KIND_SHAKE, PLAYER_CAN_SHAKE},
        {CHARACTER_SONIC, 3, 0},
        {CHARACTER_SONIC, 8, 0},
        {CHARACTER_TAILS, CARRY_KIND_MEDIUM, PLAYER_CAN_PUSH},
        {CHARACTER_KNUCKLES, CARRY_KIND_SMALL, PLAYER_CAN_CARRY},
        {CHARACTER_AMY, CARRY_KIND_SHAKE, PLAYER_CAN_SHAKE},
        {CHARACTER_E102, CARRY_KIND_LARGE, 0},
        {CHARACTER_BIG, CARRY_KIND_SMALL, PLAYER_CAN_CARRY},
        {CHARACTER_BIG, CARRY_KIND_MEDIUM, PLAYER_CAN_PUSH | PLAYER_CAN_CARRY},
        {CHARACTER_BIG, CARRY_KIND_LARGE, PLAYER_CAN_PUSH | PLAYER_CAN_CARRY},
        {CHARACTER_BIG, CARRY_KIND_SHAKE, PLAYER_CAN_SHAKE},
        {CHARACTER_BIG, 9, 0},
        {CHARACTER_EGGMAN, CARRY_KIND_SMALL, 0},
        {CHARACTER_TIKAL, CARRY_KIND_MEDIUM, 0},
    };
    size_t i;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        reset();
        start(0, cases[i].character);
        touch(cases[i].kind, CARRY_HOLDABLE);
        CHECK_INT(player_carry_flags(&work), cases[i].flags);
    }
}

TEST(a_touch_carries_nothing_held_hurt_or_not_holdable)
{
    reset();
    start(0, CHARACTER_SONIC);
    touch(CARRY_KIND_SMALL, CARRY_HOLDABLE);
    CHECK_INT(player_carry_flags(&work), PLAYER_CAN_CARRY);
    other_work.flags = CARRY_HOLDABLE | CARRY_HELD;
    CHECK_INT(player_carry_flags(&work), 0);
    other_work.flags = 0;
    CHECK_INT(player_carry_flags(&work), 0);
    other_work.flags = CARRY_HOLDABLE;
    work.flags = PLAYER_HURT;
    CHECK_INT(player_carry_flags(&work), 0);
    work.flags = 0;
    collision.flags = COLLISION_HIT;
    CHECK_INT(player_carry_flags(&work), 0);
    collision.flags = COLLISION_HIT_SIDE;
    CHECK_INT(player_carry_flags(&work), 0);
    collision.flags = COLLISION_HIT | COLLISION_HIT_SIDE;
    collision.hit = NULL;
    CHECK_INT(player_carry_flags(&work), 0);
}

/* holding something, the flags are those of what it holds, whatever it
 * touches */
TEST(a_held_thing_gives_the_carry_flags)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_BIG);
    touch(CARRY_KIND_SMALL, CARRY_HOLDABLE);
    record->held = &other_task;
    other_work.id = CARRY_KIND_LARGE;
    other_work.flags = CARRY_HELD;
    work.flags = PLAYER_HOLDING;
    collision.flags = 0;
    collision.hit = NULL;
    CHECK_INT(player_carry_flags(&work), PLAYER_CAN_PUSH | PLAYER_CAN_CARRY);
    /* without a record of its own */
    other_work.collision = NULL;
    CHECK_INT(player_carry_flags(&work), 0);
    other_work.collision = &other_collision;
    other_task.work = NULL;
    CHECK_INT(player_carry_flags(&work), 0);
    other_task.work = &other_work;
    /* the US release wants it to move, too */
    other_task.motion = NULL;
#ifdef SA_US
    CHECK_INT(player_carry_flags(&work), 0);
#else
    CHECK_INT(player_carry_flags(&work), PLAYER_CAN_PUSH | PLAYER_CAN_CARRY);
#endif
}

TEST(only_a_shaking_kind_is_shakable)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_SONIC);
    CHECK_INT(player_touches_shakable(&work, &motion, record), FALSE);
    touch(CARRY_KIND_SHAKE, 0);
    CHECK_INT(player_touches_shakable(&work, &motion, record), TRUE);
    other_work.id = CARRY_KIND_LARGE;
    CHECK_INT(player_touches_shakable(&work, &motion, record), FALSE);
    /* the flags don't matter */
    other_work.id = CARRY_KIND_SHAKE;
    collision.flags = 0;
    CHECK_INT(player_touches_shakable(&work, &motion, record), TRUE);
}

static NJS_MOTION shake_motion;
static NJS_ACTION shake_action;
static struct player_action shake_actions[3];

/* a shake pushes what it shakes away from the wall's normal, flat, by how
 * near the action is to its middle frame */
TEST(a_shake_pushes_hardest_at_the_actions_middle)
{
    static const struct {
        Float frame;
        Float strength;
    } frames[] = {{0.0F, 0.0F},  {5.0F, 0.5F},  {10.0F, 1.0F},
                  {15.0F, 0.5F}, {20.0F, 0.0F}, {10.5F, 0.95F}};
    struct player *record;
    size_t i;

    reset();
    record = start(0, CHARACTER_KNUCKLES);
    shake_motion.nbFrame = 20;
    shake_action.motion = &shake_motion;
    shake_actions[2].action = &shake_action;
    record->anim.actions = shake_actions;
    record->anim.current = 2;
    for (i = 0; i < sizeof frames / sizeof frames[0]; i++) {
        touch(CARRY_KIND_SHAKE, 0);
        hit_normal.x = 3.0F;
        hit_normal.y = 7.0F;
        hit_normal.z = 4.0F;
        record->anim.frame = frames[i].frame;
        player_shake_touched(&work, &motion, record);
        CHECK_NEAR(other_motion.accel.x, -0.6F * frames[i].strength, 1e-5F);
        /* flat: no push up or down, the sign of the zero aside */
        CHECK(other_motion.accel.y == 0.0F);
        CHECK_NEAR(other_motion.accel.z, -0.8F * frames[i].strength, 1e-5F);
    }
}

TEST(a_shake_needs_a_shaking_kind_and_a_normal)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_KNUCKLES);
    shake_motion.nbFrame = 20;
    shake_action.motion = &shake_motion;
    shake_actions[0].action = &shake_action;
    record->anim.actions = shake_actions;
    record->anim.frame = 10.0F;
    touch(CARRY_KIND_MEDIUM, 0);
    hit_normal.x = 1.0F;
    other_motion.accel.x = 9.0F;
    player_shake_touched(&work, &motion, record);
    CHECK_FLOAT(other_motion.accel.x, 9.0F);
    touch(CARRY_KIND_SHAKE, 0);
    other_motion.accel.x = 9.0F;
    hit_normal_found = FALSE;
    player_shake_touched(&work, &motion, record);
    CHECK_FLOAT(other_motion.accel.x, 9.0F);
    /* a straight up normal pushes nowhere */
    hit_normal_found = TRUE;
    hit_normal.x = 0.0F;
    hit_normal.y = 1.0F;
    hit_normal.z = 0.0F;
    player_shake_touched(&work, &motion, record);
    CHECK(other_motion.accel.x == 0.0F);
    CHECK(other_motion.accel.y == 0.0F);
    CHECK(other_motion.accel.z == 0.0F);
}

/* ---- coming up to what it touches
 * -------------------------------------------- */

/* the player turns its aim toward the wall's normal reversed, by 0x800 at a
 * time, and its heading toward its aim by 0xc00 */
TEST(coming_up_to_a_touch_turns_toward_it)
{
    reset();
    start(0, CHARACTER_SONIC);
    touch(CARRY_KIND_SMALL, 0);
    shapes[0].radius = 5.0F;
    other_work.pos.x = 100.0F;
    /* the normal points back along -z: the thing lies along +z, 0x4000 */
    hit_normal.z = -1.0F;
    motion.aim.y = 0;
    work.ang.y = 0;
    player_approach_touched(&work, &motion);
    CHECK_INT(motion.aim.y, 0x800);
    CHECK_INT(work.ang.y, 0x800);
    player_approach_touched(&work, &motion);
    CHECK_INT(motion.aim.y, 0x1000);
    CHECK_INT(work.ang.y, 0x1000);
    motion.aim.y = 0x3c00;
    work.ang.y = 0x2000;
    player_approach_touched(&work, &motion);
    CHECK_INT(motion.aim.y, 0x4000);
    CHECK_INT(work.ang.y, 0x2c00);
}

/* each kind keeps the player its reach plus the player's radius from its
 * middle, flat: nearer, the player stays; at or past it, it steps back
 * along the normal */
TEST(coming_up_to_a_touch_steps_in_only_from_past_its_reach)
{
    static const struct {
        Uint8 kind;
        Float reach;
    } kinds[] = {{CARRY_KIND_SMALL, 2.22F},
                 {CARRY_KIND_MEDIUM, 7.5F},
                 {CARRY_KIND_LARGE, 27.5F}};
    size_t i;

    for (i = 0; i < sizeof kinds / sizeof kinds[0]; i++) {
        Float reach = kinds[i].reach + 5.0F;

        reset();
        start(0, CHARACTER_SONIC);
        touch(kinds[i].kind, 0);
        shapes[0].radius = 5.0F;
        shapes[0].center.x = 1.0F;
        shapes[0].center.y = 50.0F;
        hit_normal.x = -0.6F;
        hit_normal.y = 0.0F;
        hit_normal.z = -0.8F;
        /* a little nearer than the reach, and far off along y */
        other_work.pos.x = 1.0F + (reach - 0.01F);
        other_work.pos.y = -300.0F;
        work.pos.x = 10.0F;
        player_approach_touched(&work, &motion);
        CHECK_FLOAT(work.pos.x, 10.0F);
        CHECK_FLOAT(work.pos.z, 0.0F);
        other_work.pos.x = 1.0F + reach + 0.01F;
        player_approach_touched(&work, &motion);
        CHECK_NEAR(work.pos.x, 10.6F, 1e-5F);
        CHECK_NEAR(work.pos.z, 0.8F, 1e-5F);
#ifdef SA_US
        CHECK_INT(us_player_flag_8c1bdfe0, 1);
        us_player_flag_8c1bdfe0 = 0;
#endif
    }
}

TEST(coming_up_to_a_touch_of_another_kind_or_none)
{
    reset();
    start(0, CHARACTER_SONIC);
    touch(9, 0);
    shapes[0].radius = 5.0F;
    hit_normal.x = -1.0F;
    other_work.pos.x = 30.0F;
    /* the Japanese release takes the large reach for any other kind; the
     * US one gives up */
#ifdef SA_US
    CHECK_INT(player_approach_touched(&work, &motion), 0);
    CHECK_FLOAT(work.pos.x, 0.0F);
    CHECK_INT(us_player_flag_8c1bdfe0, 0);
    other_work.pos.x = 33.0F;
    CHECK_INT(player_approach_touched(&work, &motion), 0);
    CHECK_FLOAT(work.pos.x, 0.0F);
#else
    player_approach_touched(&work, &motion);
    CHECK_FLOAT(work.pos.x, 0.0F);
    other_work.pos.x = 33.0F;
    player_approach_touched(&work, &motion);
    CHECK_FLOAT(work.pos.x, 1.0F);
#endif
    /* with nothing touched it turns, and goes no further */
    collision.hit = NULL;
    work.pos.x = 0.0F;
    motion.aim.y = 0x4000;
#ifdef SA_US
    CHECK_INT(player_approach_touched(&work, &motion), 0);
#else
    player_approach_touched(&work, &motion);
#endif
    CHECK_INT(motion.aim.y, 0x3800);
    CHECK_FLOAT(work.pos.x, 0.0F);
}

#ifdef SA_US
TEST(the_us_release_says_whether_it_came_up_to_the_touch)
{
    reset();
    start(0, CHARACTER_SONIC);
    touch(CARRY_KIND_MEDIUM, 0);
    shapes[0].radius = 5.0F;
    hit_normal.x = -1.0F;
    other_work.pos.x = 1.0F;
    CHECK_INT(player_approach_touched(&work, &motion), 1);
    CHECK_INT(us_player_flag_8c1bdfe0, 0);
    /* with no normal, it neither turns nor moves */
    hit_normal_found = FALSE;
    motion.aim.y = 0x100;
    other_work.pos.x = 100.0F;
    CHECK_INT(player_approach_touched(&work, &motion), 0);
    CHECK_INT(motion.aim.y, 0x100);
    CHECK_FLOAT(work.pos.x, 0.0F);
}
#endif

/* ---- which way is up
 * ----------------------------------------------------------- */

TEST(upright_until_turned_past_a_quarter)
{
    reset();
    CHECK_INT(player_upright(&work), TRUE);
    work.ang.x = 0x3f00;
    CHECK_INT(player_upright(&work), TRUE);
    work.ang.x = 0x4100;
    CHECK_INT(player_upright(&work), FALSE);
    work.ang.x = (Angle)0x8000;
    CHECK_INT(player_upright(&work), FALSE);
    work.ang.x = (Angle)0xc100;
    CHECK_INT(player_upright(&work), TRUE);
    work.ang.x = 0;
    work.ang.z = 0x4100;
    CHECK_INT(player_upright(&work), FALSE);
    work.ang.z = 0x3f00;
    CHECK_INT(player_upright(&work), TRUE);
    /* a heading alone never tips it */
    work.ang.z = 0;
    work.ang.y = 0x7000;
    CHECK_INT(player_upright(&work), TRUE);
    /* the heading turns the tip: a half turn of x and z rights it */
    work.ang.x = (Angle)0x8000;
    work.ang.z = (Angle)0x8000;
    CHECK_INT(player_upright(&work), TRUE);
    CHECK_INT(_stack_size_, 1);
}

/* ---- the stick
 * -------------------------------------------------------------------- */

TEST(the_stick_reads_its_angle_and_stroke)
{
    Angle ang = 0;
    Float stroke = 0.0F;

    reset();
    start(1, CHARACTER_SONIC);
    CHECK_INT(player_read_stick(&work, &ang, &stroke), FALSE);
    pad_sticks[1].ang = 0x1234;
    pad_sticks[1].stroke = 0.5F;
    CHECK_INT(player_read_stick(&work, &ang, &stroke), TRUE);
    CHECK_INT(ang, 0x1234);
    CHECK_FLOAT(stroke, 0.5F);
    /* either may be left out */
    CHECK_INT(player_read_stick(&work, NULL, NULL), TRUE);
    /* another slot's stick doesn't count */
    pad_sticks[1].stroke = 0.0F;
    pad_sticks[0].stroke = 1.0F;
    CHECK_INT(player_read_stick(&work, &ang, &stroke), FALSE);
}

TEST(a_launch_takes_the_stick_away_but_not_on_a_path)
{
    struct player *record;
    Angle ang = 0;

    reset();
    record = start(0, CHARACTER_SONIC);
    pad_sticks[0].ang = 0x40;
    pad_sticks[0].stroke = 1.0F;
    record->launch_steps = 3;
    CHECK_INT(player_read_stick(&work, &ang, NULL), FALSE);
    CHECK_INT(ang, 0);
    work.flags = PLAYER_ON_PATH;
    CHECK_INT(player_read_stick(&work, &ang, NULL), TRUE);
    CHECK_INT(ang, 0x40);
}

TEST(an_event_drives_the_stick_by_its_action)
{
    Angle ang = 7;

    reset();
    start(0, CHARACTER_SONIC);
    work.flags = PLAYER_EVENT_DRIVEN;
    pad_sticks[0].stroke = 1.0F;
    CHECK_INT(player_read_stick(&work, &ang, NULL), FALSE);
    event.action = 3;
    CHECK_INT(player_read_stick(&work, &ang, NULL), TRUE);
    CHECK_INT(ang, 7);
}

/* curled up on Casinopolis' pinball tables, acts 2 and 3, Sonic rolls on
 * along his heading with the stick let go */
TEST(on_the_pinball_tables_sonic_rolls_on_without_the_stick)
{
    static const struct {
        int character;
        Sint16 flags;
        Uint16 act;
        Bool rolls;
    } cases[] = {
        {CHARACTER_SONIC, PLAYER_BALL, STAGE_ACT(STAGE_CASINO, 2), TRUE},
        {CHARACTER_SONIC, PLAYER_BALL, STAGE_ACT(STAGE_CASINO, 3), TRUE},
        {CHARACTER_SONIC, PLAYER_BALL, STAGE_ACT(STAGE_CASINO, 1), FALSE},
        {CHARACTER_SONIC, PLAYER_BALL, STAGE_ACT(STAGE_CASINO, 4), FALSE},
        {CHARACTER_SONIC, PLAYER_BALL, STAGE_ACT(STAGE_CASINO + 1, 2), FALSE},
        {CHARACTER_SONIC, 0, STAGE_ACT(STAGE_CASINO, 2), FALSE},
        {CHARACTER_TAILS, PLAYER_BALL, STAGE_ACT(STAGE_CASINO, 2), FALSE},
    };
    size_t i;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        Angle ang = 0;
        Float stroke = 9.0F;

        reset();
        start(0, cases[i].character);
        work.flags = cases[i].flags;
        work.ang.y = 0x2345;
        stage_act = cases[i].act;
        CHECK_INT(player_read_stick(&work, &ang, &stroke), cases[i].rolls);
        CHECK_INT(ang, cases[i].rolls ? 0x2345 : 0);
        CHECK_FLOAT(stroke, cases[i].rolls ? 0.0F : 9.0F);
        CHECK_INT(player_read_stick(&work, NULL, NULL), cases[i].rolls);
    }
}

TEST(the_stick_pulled_back_past_135_degrees_turns_back)
{
    reset();
    start(0, CHARACTER_SONIC);
    work.ang.y = 0x1000;
    pad_sticks[0].stroke = 1.0F;
    pad_sticks[0].ang = 0x7000;
    CHECK_INT(player_stick_back_or_end_event(&work, &motion), FALSE);
    pad_sticks[0].ang = 0x7001;
    CHECK_INT(player_stick_back_or_end_event(&work, &motion), TRUE);
    pad_sticks[0].ang = (Angle)(0x1000 - 0x6001);
    CHECK_INT(player_stick_back_or_end_event(&work, &motion), TRUE);
    /* not on a path, and not without the stick */
    work.flags = PLAYER_ON_PATH;
    CHECK_INT(player_stick_back_or_end_event(&work, &motion), FALSE);
    work.flags = 0;
    pad_sticks[0].stroke = 0.0F;
    CHECK_INT(player_stick_back_or_end_event(&work, &motion), FALSE);
}

TEST(an_events_done_action_ends_it_and_stops_the_player)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_SONIC);
    work.flags = PLAYER_EVENT_DRIVEN | PLAYER_BALL;
    event.action = EVENT_ACTION_DONE + 1;
    record->speed.x = 3.0F;
    CHECK_INT(player_stick_back_or_end_event(&work, &motion), FALSE);
    CHECK_INT(work.flags, PLAYER_EVENT_DRIVEN | PLAYER_BALL);
    event.action = EVENT_ACTION_DONE;
    CHECK_INT(player_stick_back_or_end_event(&work, &motion), TRUE);
    CHECK_INT(work.flags, PLAYER_BALL);
    CHECK_INT(event.action, 0);
    CHECK_FLOAT(record->speed.x, 0.0F);
}

/* ---- jump
 * ------------------------------------------------------------------------ */

TEST(jump_is_pressed_or_taken_by_a_panel)
{
    struct player *record;

    reset();
    record = start(1, CHARACTER_SONIC);
    CHECK_INT(player_jump_pressed(&work, record), PLAYER_JUMP_NONE);
    pad_records[1].press = 0x2;
    CHECK_INT(player_jump_pressed(&work, record), PLAYER_JUMP_PRESSED);
    panel_ready = 1;
    CHECK_INT(player_jump_pressed(&work, record), PLAYER_JUMP_PANEL);
    panel_ready = -1;
    CHECK_INT(player_jump_pressed(&work, record), PLAYER_JUMP_PRESSED);
    /* held, not pressed, is nothing; nor is an event's */
    pad_records[1].press = 0;
    pad_records[1].on = 0x2;
    CHECK_INT(player_jump_pressed(&work, record), PLAYER_JUMP_NONE);
    pad_records[1].press = 0x2;
    work.flags = PLAYER_EVENT_DRIVEN;
    CHECK_INT(player_jump_pressed(&work, record), PLAYER_JUMP_NONE);
    work.flags = 0;
    pad_records[1].press = 0x0;
    pad_records[0].press = 0x2;
    CHECK_INT(player_jump_pressed(&work, record), PLAYER_JUMP_NONE);
}

/* a held jump grows for jump_hold_steps steps, counting each one it's held,
 * and on past them */
TEST(a_held_jump_counts_its_steps_to_the_characters_limit)
{
    struct player *record;
    int i;

    reset();
    record = start(0, CHARACTER_SONIC);
    pad_records[0].on = 0x2;
    for (i = 0; i < 60; i++) {
        CHECK_INT(player_count_jump_hold(&work, record), TRUE);
    }
    CHECK_INT(record->jump_steps, 60);
    CHECK_INT(player_count_jump_hold(&work, record), FALSE);
    CHECK_INT(record->jump_steps, 61);
    /* let go, it counts nothing */
    record->jump_steps = 3;
    pad_records[0].on = 0;
    CHECK_INT(player_count_jump_hold(&work, record), FALSE);
    CHECK_INT(record->jump_steps, 3);
    pad_records[0].on = 0x2;
    work.flags = PLAYER_EVENT_DRIVEN;
    CHECK_INT(player_count_jump_hold(&work, record), FALSE);
    CHECK_INT(record->jump_steps, 3);
}

/* ---- walls
 * -------------------------------------------------------------------- */

/* a wall whose normal points back along -x lies at angle 0 */
static void wall_at_0(void)
{
    hit_normal.x = -1.0F;
    hit_normal.y = 0.0F;
    hit_normal.z = 0.0F;
}

/* the heading's turn from the wall: past 135 degrees away, past 73.125
 * across, past 39.375 askew, else head on */
TEST(the_heading_faces_a_wall_by_its_turn_from_it)
{
    static const struct {
        Angle ang;
        int face;
    } cases[] = {
        {0, PLAYER_WALL_HEAD_ON},          {0x1c00, PLAYER_WALL_HEAD_ON},
        {0x1c01, PLAYER_WALL_ASKEW},       {-0x1c01, PLAYER_WALL_ASKEW},
        {0x3400, PLAYER_WALL_ASKEW},       {0x3401, PLAYER_WALL_ACROSS},
        {0x6000, PLAYER_WALL_ACROSS},      {0x6001, PLAYER_WALL_AWAY},
        {(Angle)0x8000, PLAYER_WALL_AWAY}, {-0x6001, PLAYER_WALL_AWAY},
    };
    size_t i;

    reset();
    start(0, CHARACTER_SONIC);
    wall_at_0();
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        work.ang.y = cases[i].ang;
        CHECK_INT(player_face_wall(&work, &motion), cases[i].face);
    }
    /* the wall's own angle counts: one along +z lies at 0x4000 */
    hit_normal.x = 0.0F;
    hit_normal.z = -1.0F;
    work.ang.y = 0x4000;
    CHECK_INT(player_face_wall(&work, &motion), PLAYER_WALL_HEAD_ON);
    work.ang.y = 0;
    CHECK_INT(player_face_wall(&work, &motion), PLAYER_WALL_ACROSS);
}

/* the stick's turn from the wall, askew past 28.125 degrees */
TEST(the_stick_pushes_into_a_wall_by_its_turn_from_it)
{
    static const struct {
        Angle ang;
        int face;
    } cases[] = {
        {0, PLAYER_WALL_HEAD_ON},     {0x1400, PLAYER_WALL_HEAD_ON},
        {0x1401, PLAYER_WALL_ASKEW},  {0x3400, PLAYER_WALL_ASKEW},
        {0x3401, PLAYER_WALL_ACROSS}, {0x6000, PLAYER_WALL_ACROSS},
        {0x6001, PLAYER_WALL_AWAY},
    };
    size_t i;

    reset();
    start(0, CHARACTER_SONIC);
    wall_at_0();
    /* the heading doesn't count */
    work.ang.y = (Angle)0x8000;
    CHECK_INT(player_stick_into_wall(&work, &motion), PLAYER_WALL_NO_STICK);
    pad_sticks[0].stroke = 1.0F;
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        pad_sticks[0].ang = cases[i].ang;
        CHECK_INT(player_stick_into_wall(&work, &motion), cases[i].face);
    }
    work.flags = PLAYER_EVENT_DRIVEN;
    event.action = 1;
    CHECK_INT(player_stick_into_wall(&work, &motion), PLAYER_WALL_NO_STICK);
}

/* the motion's turn from the wall's normal, reversed: the angle between the
 * normal and the way back the player came */
TEST(the_motion_meets_a_wall_by_its_turn_from_it)
{
    static const struct {
        Float degrees;
        int face;
    } cases[] = {
        {0.0F, PLAYER_WALL_HEAD_ON}, {27.0F, PLAYER_WALL_HEAD_ON},
        {29.5F, PLAYER_WALL_ASKEW},  {72.0F, PLAYER_WALL_ASKEW},
        {74.5F, PLAYER_WALL_ACROSS}, {134.0F, PLAYER_WALL_ACROSS},
        {136.0F, PLAYER_WALL_AWAY},  {180.0F, PLAYER_WALL_AWAY},
    };
    size_t i;

    reset();
    start(0, CHARACTER_SONIC);
    hit_normal.x = 0.0F;
    hit_normal.y = 0.0F;
    hit_normal.z = 1.0F;
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        Float r = cases[i].degrees * 3.14159265F / 180.0F;

        /* the way back makes the angle with z; the speed is three times
         * it, reversed */
        motion.speed.x = -3.0F * sinf(r);
        motion.speed.y = 0.0F;
        motion.speed.z = -3.0F * cosf(r);
        CHECK_INT(player_move_into_wall(&work, &motion), cases[i].face);
    }
    /* still, there is no way back: a right angle */
    motion.speed.x = motion.speed.y = motion.speed.z = 0.0F;
    CHECK_INT(player_move_into_wall(&work, &motion), PLAYER_WALL_ACROSS);
}

/* ---- targets
 * ------------------------------------------------------------------------ */

TEST(each_slot_looks_at_its_own_near_list)
{
    static struct task_work near_work;

    reset();
    near_tasks[0].work = NULL;
    near_tasks_player1[0].work = NULL;
    CHECK_INT(player_has_target(0), FALSE);
    CHECK_INT(player_has_target(1), FALSE);
    near_tasks[0].work = &near_work;
    CHECK_INT(player_has_target(0), TRUE);
    CHECK_INT(player_has_target(1), FALSE);
    CHECK_INT(player_has_target(5), FALSE);
    near_tasks[0].work = NULL;
    near_tasks_player1[0].work = &near_work;
    CHECK_INT(player_has_target(0), FALSE);
    CHECK_INT(player_has_target(1), TRUE);
    CHECK_INT(player_has_target(5), TRUE);
}

static struct task_work target_works[3];
static struct collision_work target_collisions[3];
static struct collision_shape target_shapes[3];

static void near_target(struct near_task *list, int i, Float distance, Float x,
                        Float z)
{
    memset(&target_works[i], 0, sizeof target_works[i]);
    target_works[i].pos.x = x;
    target_works[i].pos.z = z;
    target_works[i].collision = &target_collisions[i];
    target_collisions[i].shapes = &target_shapes[i];
    memset(&target_shapes[i], 0, sizeof target_shapes[i]);
    list[i].work = &target_works[i];
    list[i].distance = distance;
    list[i + 1].work = NULL;
}

/* the nearest in the list, the first of two as near: its center less the
 * player's sets the aim, and the heading turns 0x1000 toward it */
TEST(the_player_turns_to_its_nearest_target)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_SONIC);
    near_target(near_tasks, 0, 50.0F, 10.0F, 0.0F);
    near_target(near_tasks, 1, 20.0F, 0.0F, 10.0F);
    near_target(near_tasks, 2, 20.0F, -10.0F, 0.0F);
    player_turn_to_target(&work, &motion, record);
    CHECK_INT(motion.aim.y, 0x4000);
    CHECK_INT(work.ang.y, 0x1000);
    /* the centers count: its shape's center and the player's own */
    target_shapes[1].center.x = 5.0F;
    target_shapes[1].center.z = 0.0F;
    shapes[0].center.x = 15.0F;
    shapes[0].center.z = 20.0F;
    work.ang.y = 0;
    player_turn_to_target(&work, &motion, record);
    /* (0 + 5 - 15, 10 - 20): down along -x and -z */
    CHECK_INT(motion.aim.y, 0xa000);
    CHECK_INT(work.ang.y, (Angle)0xf000);
    /* the second slot takes its own list */
    near_tasks[0].work = NULL;
    PLAYER_VARS(&work)->player = 1;
    shapes[0].center.x = shapes[0].center.z = 0.0F;
    near_target(near_tasks_player1, 0, 1.0F, 0.0F, -10.0F);
    work.ang.y = (Angle)0xc800;
    player_turn_to_target(&work, &motion, record);
    CHECK_INT(motion.aim.y, 0xc000);
    CHECK_INT(work.ang.y, 0xc000);
}

/* with none near, the stick turns it: in the air, its aim is its heading */
TEST(without_a_target_the_stick_turns_the_player)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_SONIC);
    near_tasks[0].work = NULL;
    work.ang.y = 0x1234;
    motion.aim.y = 0;
    player_turn_to_target(&work, &motion, record);
    CHECK_INT(motion.aim.y, 0x1234);
}
