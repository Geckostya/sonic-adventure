/* modules/stg09/hand.c: the claw that grabs player 0 and shakes its rings
 * out into the gold heap */
#include "check.h"

#include <kamui.h>
#include <mathf.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <stdlib.h>

/* it rounds a matrix's address down as a Uint32, which a 64-bit host's
 * doesn't fit */
#define Uint32 size_t
#include "stg09/hand.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define HAND CHILD(0)
#define FRAMES 120

static NJS_MATRIX stack[16];
static NJS_MOTION action_motion;
static struct task_work heroes[2];
static struct player hero_state;
static Bool leaves, editing, switch_on, no_pose;
static int nearest_slot, rings, heap;
static Float jaw_gap, jaw_height, posed_frame;
static int stops, saves, modes_reset, holds, coins, jaw_sounds;
static int claw_sounds, ring_sounds, counters, shakes, shake_power;
static Float coin_ground, burst_rise;
static NJS_POINT3 held_at, saved_at;
static Angle held[3];
static int trees, motions;
static Float motion_frame;
static NJS_POINT3 drawn_side;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 62510.0F);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

int player_nearest(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &HAND->pos);
    return nearest_slot;
}

struct player *player_get(Uint8 number)
{
    CHECK_INT(number, 0);
    return &hero_state;
}

Bool switch_is_on(Uint32 id)
{
    CHECK_INT((int)id, 1);
    return switch_on;
}

void switch_set(Uint32 id, Bool on)
{
    CHECK_INT((int)id, 1);
    CHECK_INT(on, FALSE);
    switch_on = FALSE;
}

int ring_count(void)
{
    return rings;
}

void ring_add(int count)
{
    rings += count;
}

int gold_heap_get_rings(void)
{
    return heap;
}

Bool gold_heap_set_rings(int count)
{
    heap = count;
    return TRUE;
}

Bool counter_set(int index, int value)
{
    CHECK(index == 1 || index == 2);
    CHECK_INT(value, heap);
    counters += index;
    return TRUE;
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    CHECK_FLOAT(x, 0.0F);
    CHECK_FLOAT(y, 0.0F);
    CHECK_FLOAT(z, 0.0F);
}

void player_event_stop(Uint8 player)
{
    CHECK_INT(player, nearest_slot);
    stops++;
}

void restart_save(NJS_POINT3 *pos, struct angles *ang)
{
    CHECK_PTR(ang, &heroes[nearest_slot].ang);
    saved_at = *pos;
    saves++;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    CHECK_INT(mode, PLAYER_MODE_RESET);
    modes_reset++;
}

void player_set_angles(Uint8 player, Angle x, Angle y, Angle z)
{
    CHECK_INT(player, 0);
    held[0] = x;
    held[1] = y;
    held[2] = z;
}

void player_set_position(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    held_at.x = x;
    held_at.y = y;
    held_at.z = z;
    holds++;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(freq, power == 3 ? 20 : 15);
    CHECK_INT(time, 1);
    shake_power = power;
    shakes++;
}

Bool coin_spray_add(NJS_POINT3 *pos, NJS_VECTOR *velocity, Float spread,
                    Float ground, Float scale)
{
    CHECK_FLOAT(pos->y, held_at.y);
    CHECK_FLOAT(velocity->x, 0.0F);
    CHECK_FLOAT(velocity->z, 0.0F);
    CHECK_FLOAT(spread, 3.0F);
    CHECK_FLOAT(scale, 1.0F);
    coin_ground = ground;
    if (coins++) {
        burst_rise = velocity->y;
    } else {
        CHECK_FLOAT(velocity->y, 1.0F);
    }
    return TRUE;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    if (se == 272) {
        jaw_sounds++;
    } else {
        CHECK_INT(se, SE_RINGS_LOST);
        ring_sounds++;
    }
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    CHECK_INT(se, 271);
    CHECK_INT(id, (int)(size_t)HAND);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 5);
    claw_sounds++;
    return 0;
}

/* two jaws upright, jaw_gap apart along x, whose tips hang at jaw_height */
Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, NULL);
    CHECK_PTR(action, &hand_action);
    CHECK(node == 10 || node == 11);
    CHECK_INT((int)((size_t)out & 7), 0);
    if (no_pose) {
        return FALSE;
    }
    posed_frame = frame;
    njPushMatrix(NULL);
    njTranslate(NULL, node == 10 ? jaw_gap * -0.5F : jaw_gap * 0.5F,
                jaw_height + 10.0F, 0.0F);
    njGetMatrix(out);
    njPopMatrix(1);
    return TRUE;
}

void casino_set_texture(int acts)
{
    CHECK_INT(acts, CASINO_TEXTURES_ACTS_12);
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &hand_object);
    drawn_side = placed(1.0F, 0.0F, 0.0F);
    trees++;
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    CHECK_PTR(object, &hand_object);
    CHECK_PTR(motion, &hand_motion);
    motion_frame = frame;
    motions++;
}

/* a hand at 100, 200, 300 after its first step, ready to grab player 0, who
 * holds 50 rings */
static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(heroes, 0, sizeof heroes);
    memset(&hero_state, 0, sizeof hero_state);
    player_work[0] = &heroes[0];
    player_work[1] = &heroes[1];
    hero_state.consts.height = 4.0F;
    hero_state.shadow.below = 7.0F;
    hand_motion.nbFrame = action_motion.nbFrame = FRAMES;
    hand_action.motion = &action_motion;
    leaves = editing = no_pose = FALSE;
    switch_on = TRUE;
    nearest_slot = heap = 0;
    rings = 50;
    jaw_gap = 30.0F;
    jaw_height = 50.0F;
    stops = saves = modes_reset = holds = coins = jaw_sounds = 0;
    claw_sounds = ring_sounds = counters = shakes = shake_power = 0;
    trees = motions = 0;
    frame_step = 0;
    task_create(TASK_WORK, 2, hand_step);
    HAND->pos.x = 100.0F;
    HAND->pos.y = 200.0F;
    HAND->pos.z = 300.0F;
    STEP_CHILD(0);
}

/* the next step is step timer of mode */
static void step_at(int mode, int timer)
{
    HAND->mode = (Sint8)mode;
    TASK_TIMER(HAND) = (Uint16)(timer - 1);
    STEP_CHILD(0);
}

/* a grabbing hand that holds player 0 and whose grip last stood at 49 */
static void hold(Float rise)
{
    begin();
    HOLDING(HAND) = TRUE;
    VARS(HAND)->gap = 10.0F;
    VARS(HAND)->rise = rise;
    jaw_gap = 10.0F;
    children[0].shapes[GRIP_SHAPE].center.y = 49.0F;
}

/* ---- the wait ------------------------------------------------------------ */

TEST(it_starts_waiting)
{
    begin();
    CHECK_INT(HAND->mode, HAND_WAITING);
    CHECK_INT(children[0].collision.count, 2);
    STEP_CHILD(0);
    CHECK_INT(registered, 1);
    CHECK(children[0].shapes[GRIP_SHAPE].flags & SHAPE_OFF);
    CHECK_INT(HAND->timer, 1);
    children[0].task.destructor(&children[0].task);
}

TEST(it_does_nothing_in_the_editor_or_as_it_leaves)
{
    begin();
    editing = TRUE;
    STEP_CHILD(0);
    CHECK_INT(trees, 1); /* but draw */
    CHECK_INT(HAND->timer, 0);
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_INT(trees, 1);
    children[0].task.step = hand_step;
    STEP_CHILD(0);
    CHECK(children[0].task.step == hand_step);
    leaves = FALSE;
    children[0].collision.count = 0;
    STEP_CHILD(0);
    CHECK_INT(children[0].collision.count, 0);
}

TEST(it_grabs_after_100_steps_with_its_switch_on_and_room_in_the_heap)
{
    static const struct {
        int timer;
        Bool on;
        int heap, rings;
        Bool grabs, stays_on;
    } cases[] = {{101, TRUE, 0, 50, TRUE, TRUE},
                 {100, TRUE, 0, 50, FALSE, TRUE},
                 {101, FALSE, 0, 50, FALSE, FALSE},
                 {101, TRUE, 9999, 1, TRUE, TRUE},
                 {101, TRUE, 10000, 50, FALSE, TRUE},
                 {101, TRUE, 0, 0, FALSE, FALSE}}; /* it wants rings */
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        nearest_slot = 1;
        heroes[1].pos.x = 77.0F;
        switch_on = cases[i].on;
        heap = cases[i].heap;
        rings = cases[i].rings;
        HOLDING(HAND) = TRUE;
        FALL_STEPS(HAND) = 9;
        step_at(HAND_WAITING, cases[i].timer);
        CHECK_INT(HAND->mode, cases[i].grabs ? HAND_GRABBING : HAND_WAITING);
        CHECK_INT(HAND->timer, cases[i].grabs ? 0 : cases[i].timer);
        CHECK_INT(switch_on, cases[i].stays_on);
        CHECK_INT(stops, cases[i].grabs);
        CHECK_INT(saves, cases[i].grabs);
        CHECK_INT(hero_state.launch_steps, cases[i].grabs ? 10 : 0);
        if (cases[i].grabs) {
            CHECK_FLOAT(saved_at.x, 77.0F);
            CHECK_INT(HOLDING(HAND), FALSE);
            CHECK_INT(FALL_STEPS(HAND), 0);
        }
    }
}

TEST(its_timer_holds_at_its_top)
{
    begin();
    switch_on = FALSE;
    step_at(HAND_WAITING, 65536);
    CHECK_INT(TASK_TIMER(HAND), 65535);
}

/* ---- the grab ------------------------------------------------------------ */

TEST(the_grip_follows_the_jaws_tips)
{
    begin();
    step_at(HAND_GRABBING, 10);
    CHECK_FLOAT(posed_frame, 10.0F * 0.3F);
    CHECK_AT(children[0].shapes[GRIP_SHAPE].center, 0.0F, 49.0F, 0.0F);
    CHECK_NEAR(children[0].collision.radius, 59.0F, 1e-3F);
    CHECK_NEAR(VARS(HAND)->gap, 30.0F, 1e-4F);
    CHECK_NEAR(VARS(HAND)->rise, 49.0F, 1e-3F);
    CHECK_INT(claw_sounds, 1);
    jaw_height = 45.0F;
    step_at(HAND_GRABBING, 11);
    CHECK_NEAR(VARS(HAND)->rise, -5.0F, 1e-3F);
}

TEST(the_grip_is_tested_from_frame_30_to_43)
{
    static const struct {
        int timer;
        Bool on;
    } cases[] = {{99, FALSE}, {101, TRUE}, {143, TRUE}};
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        step_at(HAND_GRABBING, cases[i].timer);
        CHECK_INT(!(children[0].shapes[GRIP_SHAPE].flags & SHAPE_OFF),
                  cases[i].on);
        CHECK_INT(HAND->mode, HAND_GRABBING);
    }
}

TEST(closing_jaws_that_touch_take_player_0)
{
    static const struct {
        Float last, gap;
        Bool hit, takes;
    } cases[] = {{15.0F, 13.7F, TRUE, TRUE},
                 {15.0F, 13.9F, TRUE, FALSE},
                 {13.0F, 13.7F, TRUE, FALSE}, /* they open */
                 {15.0F, 13.7F, FALSE, FALSE}};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        heroes[0].pos.x = 55.0F;
        VARS(HAND)->gap = cases[i].last;
        jaw_gap = cases[i].gap;
        children[0].collision.flags = cases[i].hit ? COLLISION_HIT : 0;
        step_at(HAND_GRABBING, 120);
        CHECK_INT(HOLDING(HAND), cases[i].takes);
        CHECK_INT(jaw_sounds, cases[i].takes);
        CHECK_FLOAT(GRIPPED_AT(HAND).x, cases[i].takes ? 55.0F : 0.0F);
        CHECK_INT(holds, 0); /* from the next step */
    }
}

TEST(empty_jaws_turn_back_past_frame_43)
{
    begin();
    step_at(HAND_GRABBING, 144);
    CHECK_INT(HAND->mode, HAND_RETURNING);
    CHECK_INT(HAND->timer, 0);
    CHECK_INT(switch_on, FALSE);
    step_at(HAND_RETURNING, 143);
    CHECK_INT(HAND->mode, HAND_RETURNING);
    step_at(HAND_RETURNING, 144);
    CHECK_INT(HAND->mode, HAND_WAITING);
    CHECK_INT(HAND->timer, 0);
}

/* ---- the hold ------------------------------------------------------------ */

TEST(it_holds_player_0_below_the_jaws)
{
    hold(1.0F);
    HAND->ang.y = 0x1234;
    step_at(HAND_GRABBING, 160);
    CHECK_INT(holds, 1);
    CHECK_AT(held_at, 100.0F, 246.0F, 300.0F);
    CHECK_NEAR(held[0], 0x8000, 1.0F);
    CHECK_INT(held[1], 0x1234);
    CHECK_NEAR(held[2], 0x8000, 1.0F);
    CHECK_INT(coins, 0);
    CHECK_INT(HAND->mode, HAND_GRABBING);
    CHECK(children[0].shapes[GRIP_SHAPE].flags & SHAPE_OFF);
}

TEST(its_rings_fall_from_frame_57_to_102)
{
    static const struct {
        int timer;
        Bool falls;
    } cases[] = {{189, FALSE}, {191, TRUE}, {339, TRUE}, {341, FALSE}};
    int i;

    for (i = 0; i < 4; i++) {
        hold(0.0F);
        jaw_height = 51.0F; /* it rises, from still */
        step_at(HAND_GRABBING, cases[i].timer);
        CHECK_INT(coins, cases[i].falls);
        CHECK_INT(rings, cases[i].falls ? 49 : 50);
        CHECK_INT(heap, cases[i].falls);
        CHECK_INT(ring_sounds, cases[i].falls);
        CHECK_INT(shakes, 0);
        if (cases[i].falls) {
            CHECK_FLOAT(coin_ground, 17.0F);
        }
    }
}

TEST(falling_rings_sound_every_31_steps)
{
    int i;

    hold(0.0F);
    rings = 100;
    for (i = 0; i < 31; i++) {
        coins = 0;
        step_at(HAND_GRABBING, 200);
    }
    CHECK_INT(ring_sounds, 1);
    coins = 0;
    step_at(HAND_GRABBING, 200);
    CHECK_INT(ring_sounds, 2);
    CHECK_INT(rings, 68);
}

TEST(each_reversal_bursts_nine_rings_out)
{
    static const struct {
        Float last, height;
        int rings, power, taken;
    } cases[] = {{4.0F, 45.0F, 50, 3, 10}, /* the top */
                 {-4.0F, 55.0F, 50, 4, 10}, /* the bottom */
                 {4.0F, 55.0F, 50, 0, 1},   {-4.0F, 45.0F, 50, 0, 1},
                 {4.0F, 45.0F, 6, 3, 6},    {4.0F, 45.0F, 0, 3, 0}};
    int i;

    for (i = 0; i < 6; i++) {
        hold(cases[i].last);
        rings = cases[i].rings;
        jaw_height = cases[i].height;
        step_at(HAND_GRABBING, 200);
        CHECK_INT(coins, !cases[i].rings ? 0 : cases[i].power ? 10 : 1);
        CHECK_INT(heap, cases[i].taken);
        CHECK_INT(rings, cases[i].rings - cases[i].taken);
        CHECK_INT(shake_power, cases[i].power);
        if (coins > 1) {
            CHECK_FLOAT(burst_rise, 2.0F + (0.5F * cases[i].last));
        }
    }
}

TEST(opening_jaws_let_player_0_go_without_a_ring)
{
    hold(0.0F);
    heap = 5;
    jaw_gap = 19.9F;
    step_at(HAND_GRABBING, 350);
    CHECK_INT(HOLDING(HAND), TRUE);
    jaw_gap = 20.1F;
    step_at(HAND_GRABBING, 351);
    CHECK_INT(HOLDING(HAND), FALSE);
    CHECK_INT(HAND->mode, HAND_LETTING_GO);
    CHECK_INT(HAND->timer, 351); /* the action plays on */
    CHECK_INT(rings, 0);
    CHECK_INT(heap, 55);
    CHECK_INT(counters, 3);
    CHECK_INT(modes_reset, 1);
    CHECK_INT(jaw_sounds, 1);
    step_at(HAND_LETTING_GO, 396);
    CHECK_INT(HAND->mode, HAND_LETTING_GO);
    step_at(HAND_LETTING_GO, 397);
    CHECK_INT(HAND->mode, HAND_WAITING);
    CHECK_INT(HAND->timer, 0);
}

TEST(the_actions_end_lets_player_0_go)
{
    hold(0.0F);
    step_at(HAND_GRABBING, 396);
    CHECK_INT(modes_reset, 0);
    step_at(HAND_GRABBING, 397);
    CHECK_INT(modes_reset, 1);
    CHECK_INT(HOLDING(HAND), FALSE);
    CHECK_INT(HAND->mode, HAND_WAITING);
    CHECK_INT(HAND->timer, 0);
    CHECK_FLOAT(posed_frame, 119.0F);
}

TEST(a_pose_keeps_to_the_actions_frames)
{
    NJS_POINT3 first, second;
    NJS_VECTOR first_axis, second_axis;

    begin();
    CHECK(hand_pose(-1.0F, &first, &first_axis, &second, &second_axis));
    CHECK_FLOAT(posed_frame, 0.0F);
    CHECK_AT(first, -15.0F, 60.0F, 0.0F);
    CHECK_AT(second, 15.0F, 60.0F, 0.0F);
    CHECK_AT(first_axis, 0.0F, 1.0F, 0.0F);
    CHECK_AT(second_axis, 0.0F, 1.0F, 0.0F);
    CHECK(hand_pose(500.0F, &first, &first_axis, &second, &second_axis));
    CHECK_FLOAT(posed_frame, 119.0F);
    no_pose = TRUE;
    CHECK(!hand_pose(5.0F, &first, &first_axis, &second, &second_axis));
}

/* ---- its drawing --------------------------------------------------------- */

TEST(it_draws_its_mode)
{
    static const struct {
        int mode, timer;
        Float frame;
    } cases[] = {{HAND_GRABBING, 10, 3.0F},
                 {HAND_GRABBING, 500, 119.0F},
                 {HAND_LETTING_GO, 100, 30.0F},
                 {HAND_RETURNING, 10, 40.0F},
                 {HAND_RETURNING, 200, 0.0F}};
    int i;

    begin();
    HAND->ang.y = 0x4000;
    children[0].task.draw(&children[0].task);
    CHECK_INT(trees, 1);
    CHECK_AT(drawn_side, 100.0F, 200.0F, 299.0F);
    for (i = 0; i < 5; i++) {
        HAND->mode = (Sint8)cases[i].mode;
        HAND->timer = (Sint16)cases[i].timer;
        children[0].task.draw(&children[0].task);
        CHECK_INT(motions, i + 1);
        CHECK_NEAR(motion_frame, cases[i].frame, 1e-4F);
    }
    frame_step = 1;
    children[0].task.draw(&children[0].task);
    CHECK_INT(motions, 5);
}
