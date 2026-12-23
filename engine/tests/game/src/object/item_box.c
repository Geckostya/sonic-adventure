/* src/object/item_box.c: the item box, and what each item gives */
#include <stdlib.h>

static int next_random;

static int test_rand(void)
{
    return next_random;
}

#include "check.h"

#define rand test_rand
#include "object/item_box.c"
#undef rand

#include "src/object/objects.h"

static int stage_act;
static NJS_POINT3 puff_at;
static struct placement placement;
static NJS_MATERIAL icon_material;
static Bool second_picture;
static NJS_POINT3 target_at;
static int targets;
static struct task_work *shooter;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void *heap_calloc(int count, int size)
{
    CHECK_INT(count * size, sizeof(struct lockon_target));
    return calloc((size_t)count, (size_t)size);
}

void snow_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    say("snow;");
    puff_at = *pos;
    CHECK_FLOAT(scale, 1.0F);
    CHECK_VEC(*speed, 0.0F, 1.0F, 0.0F, 0.0F);
}

void lockon_release(struct task *task)
{
    say("release;");
}

void collision_free(struct task_work *work)
{
    say("free;");
}

int present_drawing(const struct task *task)
{
    return second_picture;
}

struct task *twinkle_reflect(struct task *task)
{
    say("reflect;");
    return NULL;
}

void player_add_target(Float x, Float y, Float z, Float radius)
{
    targets++;
    place(&target_at, x, y, z);
    CHECK_FLOAT(radius, 3.0F);
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_FLOAT(x, 0.0F);
    CHECK_FLOAT(y, 2.0F);
    CHECK_FLOAT(z, 0.0F);
    say("bounce %d;", player);
}

void item_show(enum item_kind kind)
{
    say("show %d;", kind);
}

void item_explosion_start(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &WORK->pos);
    say("blast;");
}

struct task_work *e102_shot_shooter(struct task *task)
{
    return shooter;
}

void ring_add(int count)
{
    say("rings %d;", count);
}

void lives_add(Sint16 count)
{
    say("lives %d;", count);
}

void player_give_speed_up(Uint8 player)
{
    say("speed up %d;", player);
}

void player_give_invincibility(Uint8 player)
{
    say("invincible %d;", player);
}

void player_give_barrier(Uint8 player)
{
    say("barrier %d;", player);
}

void player_give_magnetic_barrier(Uint8 player)
{
    say("magnetic %d;", player);
}

static void begin(int kind)
{
    world_begin();
    present[1] = TRUE;
    character = CHARACTER_KNUCKLES;
    SELF->placement = &placement;
    SELF->motion = NULL;
    WORK->scl.x = (Float)kind;
    PLAYER_VARS(PLAYER(1))->player = 1;
    item_box_icon_model.mats = &icon_material;
}

static void step(void)
{
    item_box_step(SELF);
}

/* a box that waits */
static void waiting(int kind)
{
    begin(kind);
    step();
    WORK->mode = ITEM_BOX_WAIT;
    WORK->scl.z = 1.0F;
    world_log[0] = 0;
    draws = targets = registers = 0;
}

static void touch_top(int player)
{
    touch(WORK->collision, &players[player].task);
    WORK->collision->own_shape = 1;
}

TEST(a_made_box_grows_at_once)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    struct unit *box;

    begin(0);
    item_box_create(&pos, ITEM_BARRIER);
    box = MADE(0);
    CHECK(box->task.step == item_box_step);
    CHECK_INT(box->flags, TASK_WORK);
    CHECK_INT(box->level, 3);
    CHECK(box->task.draw == item_box_draw);
    CHECK(box->task.destructor == item_box_destroy);
    CHECK_VEC(box->body.work.pos, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_FLOAT(box->body.work.scl.x, (Float)ITEM_BARRIER);
    CHECK_FLOAT(box->body.work.scl.z, 0.0F);
    CHECK_INT(box->body.work.mode, ITEM_BOX_GROW);
    CHECK_INT(box->collision.kind, COLLISION_ITEM);
    CHECK_INT(box->collision.count, 2);
    CHECK(box->task.motion != &box->motion.motion);
    box->task.destructor(&box->task);
}

TEST(a_placed_box_starts)
{
    begin(ITEM_BARRIER);
    WORK->scl.z = 4.0F;
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_GROW);
    CHECK_FLOAT(WORK->scl.z, 0.0F);
    CHECK_INT(WORK->collision->kind, COLLISION_ITEM);
    CHECK_INT(WORK->collision->count, 2);
    CHECK(WORK->collision->shapes[0].flags & SHAPE_HURTABLE);
    CHECK(SELF->motion != NULL);
    CHECK(SELF->draw == item_box_draw);
    CHECK_INT(targets, 0);
    CHECK_LOG("keep;step children;");
}

TEST(a_box_without_a_placement_starts)
{
    begin(ITEM_BARRIER);
    SELF->placement = NULL;
    step();
    CHECK_LOG("step children;");
}

TEST(only_the_mirrors_act_reflects_it)
{
    begin(ITEM_BARRIER);
    stage_act = STAGE_TWINKLE_MIRRORS;
    step();
    CHECK_LOG("keep;reflect;step children;");
    WORK->mode = ITEM_BOX_INIT;
    stage_act = STAGE_ACT(STAGE_TWINKLE, 1);
    step();
    CHECK_LOG("keep;step children;");
}

TEST(a_used_box_opens_without_a_burst)
{
    begin(ITEM_BARRIER);
    used = TRUE;
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_OPEN);
    /* only its base draws */
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &item_box_base_model);
    world_log[0] = 0;
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_OPENED);
    CHECK_LOG("release;free;step children;");
}

TEST(a_box_out_of_range_does_nothing)
{
    begin(ITEM_BARRIER);
    leaves = TRUE;
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_INIT);
    CHECK_LOG("");
    CHECK_INT(leave_asks, 1);
}

TEST(it_asks_to_leave_twice_a_step)
{
    begin(ITEM_BARRIER);
    step();
    CHECK_INT(leave_asks, 2);
}

TEST(it_grows_for_46_steps)
{
    int steps = 0;

    begin(ITEM_BARRIER);
    step();
    step();
    CHECK_FLOAT(WORK->scl.z, 0.11F);
    while (WORK->mode == ITEM_BOX_GROW) {
        steps++;
        step();
    }
    CHECK_INT(steps, 45);
    CHECK_INT(WORK->mode, ITEM_BOX_WAIT);
    CHECK_FLOAT(WORK->scl.z, 1.0F);
    CHECK_INT(targets, 1);
    CHECK_INT(registers, 0);
}

TEST(waiting_it_spins_registers_and_is_a_target)
{
    waiting(ITEM_BARRIER);
    step();
    step();
    CHECK_FLOAT(WORK->scl.y, 6.0F);
    CHECK_INT(registers, 2);
    CHECK_INT(targets, 2);
    CHECK_VEC(target_at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_INT(WORK->mode, ITEM_BOX_WAIT);
}

TEST(kinds_past_the_ends_wrap)
{
    waiting(ITEM_BARRIER);
    WORK->scl.x = -1.0F;
    step();
    CHECK_FLOAT(WORK->scl.x, 8.0F);
    step();
    CHECK_FLOAT(WORK->scl.x, 8.0F);
    WORK->scl.x = 9.0F;
    step();
    CHECK_FLOAT(WORK->scl.x, 0.0F);
    step();
    CHECK_FLOAT(WORK->scl.x, 0.0F);
}

/* each mode's draw, by the step itself and, in the US release, by the
 * callback it sets */
TEST(each_mode_draws)
{
    static const struct {
        int mode, draws;
    } modes[] = {{ITEM_BOX_GROW, 4},
                 {ITEM_BOX_WAIT, 4},
                 {ITEM_BOX_OPEN, 1},
                 {ITEM_BOX_OPENED, 1},
                 {ITEM_BOX_STILL, 0}};
    int i;

    for (i = 0; i < 5; i++) {
        waiting(ITEM_BARRIER);
        WORK->mode = modes[i].mode;
        SELF->draw = NULL;
        step();
        CHECK_INT(draws, modes[i].draws);
#ifdef SA_US
        CHECK(SELF->draw == (modes[i].draws == 4   ? item_box_draw
                             : modes[i].draws == 1 ? item_box_draw_open
                                                   : NULL));
#endif
        WORK->mode = ITEM_BOX_INIT;
    }
}

TEST(it_waits_once_just_grown)
{
    waiting(ITEM_BARRIER);
    WORK->mode = ITEM_BOX_GROW;
    WORK->scl.z = just_before(GROWN, GROW_STEP);
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_WAIT);
}

TEST(while_editing_a_waiting_box_holds)
{
    waiting(ITEM_BARRIER);
    edit_mode = TRUE;
    touch_top(0);
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_WAIT);
    CHECK_FLOAT(WORK->scl.y, 0.0F);
    CHECK_INT(registers, 0);
}

TEST(player_0_lands_on_it_and_bounces)
{
    waiting(ITEM_5RING);
    touch_top(0);
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_OPEN);
    CHECK_LOG("bounce 0;rings 5;sound %d;show %d;step children;", SE_ITEM,
              ITEM_5RING);
    CHECK_INT(targets, 0);
    step();
    CHECK_LOG("used;snow;release;free;step children;");
    CHECK_VEC(puff_at, 10.0F, 25.0F, 30.0F, 0.0F);
    CHECK_INT(WORK->mode, ITEM_BOX_OPENED);
    CHECK_INT(WORK->collision->kind, COLLISION_OBJECT);
    CHECK_INT(WORK->collision->count, 2);
    CHECK_FLOAT(WORK->collision->shapes[0].center.y, 1.5F);
    registers = 0;
    step();
    CHECK_INT(registers, 1);
    CHECK_LOG("step children;");
}

TEST(a_player_on_the_ground_does_not_bounce)
{
    waiting(ITEM_5RING);
    PLAYER(0)->flags |= PLAYER_ON_LAND;
    touch_top(0);
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_OPEN);
    CHECK_LOG("rings 5;sound %d;show %d;step children;", SE_ITEM, ITEM_5RING);
}

/* @bug: player 1's bounce asks whether player 0 is on the ground */
TEST(player_1_bounces_while_player_0_is_off_the_ground)
{
    waiting(ITEM_5RING);
    PLAYER(1)->flags |= PLAYER_ON_LAND;
    touch_top(1);
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_OPEN);
    CHECK_LOG("bounce 1;step children;");
    waiting(ITEM_5RING);
    PLAYER(1)->flags = 0;
    PLAYER(0)->flags |= PLAYER_ON_LAND;
    touch_top(1);
    step();
    CHECK_LOG("step children;");
}

TEST(a_touch_at_its_side_does_not_open_it)
{
    waiting(ITEM_5RING);
    touch_top(0);
    WORK->collision->own_shape = 0;
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_WAIT);
    CHECK_LOG("step children;");
    CHECK_INT(registers, 1);
}

TEST(damage_opens_it_without_a_bounce)
{
    waiting(ITEM_5RING);
    touch_top(0);
    WORK->collision->own_shape = 0;
    WORK->flags |= COLLISION_DAMAGED;
    toucher.kind = COLLISION_ATTACK;
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_OPEN);
    CHECK_LOG("rings 5;sound %d;show %d;step children;", SE_ITEM, ITEM_5RING);
}

TEST(only_a_player_or_an_attack_opens_it)
{
    int kind;

    for (kind = COLLISION_PLAYER; kind <= COLLISION_OBJECT; kind++) {
        waiting(ITEM_5RING);
        touch_top(0);
        toucher.kind = kind;
        WORK->flags |= COLLISION_DAMAGED;
        step();
        CHECK_INT(WORK->mode,
                  kind <= COLLISION_ATTACK ? ITEM_BOX_OPEN : ITEM_BOX_WAIT);
        WORK->flags = 0;
        WORK->mode = ITEM_BOX_INIT;
    }
    waiting(ITEM_5RING);
    touch_top(0);
    WORK->collision->flags = 0;
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_WAIT);
}

TEST(a_kind_that_gives_nothing_opens_all_the_same)
{
    waiting(ITEM_5RING);
    item_kinds[ITEM_5RING].give = NULL;
    touch_top(0);
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_OPEN);
    CHECK_LOG("bounce 0;step children;");
}

static Bool given_to_other(int whole, int first, int second)
{
    Bool given;

    waiting(ITEM_5RING);
    character = whole;
    own_character[0] = first + 1;
    own_character[1] = second + 1;
    PLAYER(0)->flags |= PLAYER_ON_LAND;
    touch_top(1);
    step();
    CHECK_INT(WORK->mode, ITEM_BOX_OPEN);
    given = strstr(world_log, "rings 5;") != NULL;
    CHECK_INT(strstr(world_log, "show 2;") != NULL, given);
    WORK->mode = ITEM_BOX_INIT;
    return given;
}

TEST(anothers_touch_gives_it_by_the_characters)
{
    int one;
#ifdef SA_US
    const Bool us = TRUE;
#else
    const Bool us = FALSE;
#endif

    CHECK(!given_to_other(CHARACTER_KNUCKLES, CHARACTER_KNUCKLES,
                          CHARACTER_TAILS));
    CHECK(given_to_other(CHARACTER_E102, CHARACTER_E102, CHARACTER_AMY));
    CHECK_INT(given_to_other(CHARACTER_BIG, CHARACTER_BIG, CHARACTER_AMY), us);
    CHECK_INT(given_to_other(CHARACTER_SONIC, CHARACTER_SONIC, CHARACTER_AMY),
              us);
    for (one = 0; one < CHARACTER_COUNT; one++) {
        CHECK_INT(given_to_other(CHARACTER_TAILS, CHARACTER_TAILS, one),
                  one != CHARACTER_SONIC);
        CHECK_INT(given_to_other(CHARACTER_AMY, CHARACTER_SONIC, one),
                  us && one == CHARACTER_TAILS);
    }
}

TEST(a_box_without_a_placement_bursts_and_marks_nothing)
{
    waiting(ITEM_5RING);
    SELF->placement = NULL;
    WORK->mode = ITEM_BOX_OPEN;
    step();
    CHECK_LOG("snow;release;free;step children;");
}

TEST(a_still_box_collides_unseen)
{
    waiting(ITEM_5RING);
    WORK->mode = ITEM_BOX_STILL;
    step();
    CHECK_INT(registers, 1);
    CHECK_INT(draws, 0);
    CHECK_INT(WORK->mode, ITEM_BOX_STILL);
}

TEST(a_reset_box_starts_over)
{
    int mode;

    for (mode = ITEM_BOX_RESET; mode <= ITEM_BOX_RESET + 1; mode++) {
        waiting(ITEM_5RING);
        WORK->mode = mode;
        step();
        CHECK_INT(WORK->mode, ITEM_BOX_INIT);
        CHECK_INT(registers, 0);
        CHECK_INT(draws, 4);
    }
}

TEST(a_waiting_box_draws_whole_with_its_icon_turned)
{
    waiting(ITEM_BARRIER);
    WORK->scl.y = 90.0F;
    item_box_draw(SELF);
    CHECK_INT(draws, 4);
    CHECK_PTR(drawn[0].what, &item_box_base_model);
    CHECK_PTR(drawn[1].what, &item_box_glass_model);
    CHECK_PTR(drawn[2].what, &item_box_top_model);
    CHECK_PTR(drawn[3].what, &item_box_icon_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 1.0F, 0.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[2].at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[3].at, 10.0F, 27.5F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[3].x, 0.0F, 0.0F, -1.0F, 1e-3F);
    CHECK_INT(icon_material.attr_texId, 71);
    CHECK_POPPED();
}

TEST(a_growing_box_draws_at_a_fifth_of_its_growth)
{
    waiting(ITEM_BARRIER);
    WORK->mode = ITEM_BOX_GROW;
    WORK->scl.z = 2.5F;
    item_box_draw(SELF);
    CHECK_VEC(drawn[0].x, 0.5F, 0.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].y, 0.0F, 0.5F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].z, 0.0F, 0.0F, 0.5F, 1e-4F);
    CHECK_VEC(drawn[3].at, 10.0F, 23.75F, 30.0F, 1e-4F);
}

TEST(an_extra_life_has_the_characters_face)
{
    static const int faces[CHARACTER_COUNT] = {31, 0, 4, 0, 0, 1, 3, 2};
    int i;

    waiting(ITEM_1UP);
    for (i = 0; i < CHARACTER_COUNT; i++) {
        character = i;
        item_box_draw(SELF);
        CHECK_INT(icon_material.attr_texId, faces[i]);
    }
}

TEST(out_of_view_it_does_not_draw)
{
    waiting(ITEM_BARRIER);
    out_of_view = TRUE;
    item_box_draw(SELF);
    CHECK_INT(draws, 0);
}

TEST(the_second_picture_of_an_open_box_is_its_base)
{
    int mode;

    waiting(ITEM_BARRIER);
    second_picture = TRUE;
    for (mode = ITEM_BOX_GROW; mode <= ITEM_BOX_OPENED; mode++) {
        WORK->mode = mode;
        draws = 0;
        item_box_draw(SELF);
        CHECK_INT(draws, mode >= ITEM_BOX_OPEN ? 1 : 4);
    }
    second_picture = FALSE;
    draws = 0;
    item_box_draw(SELF);
    CHECK_INT(draws, 4);
}

TEST(an_open_box_draws_its_base_in_place)
{
    waiting(ITEM_BARRIER);
    WORK->mode = ITEM_BOX_OPENED;
    step();
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &item_box_base_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
#ifdef SA_US
    CHECK(SELF->draw == item_box_draw_open);
#endif
    CHECK_POPPED();
}

/* what each item gives, in Knuckles' game and in E-102's */
static void check_gift(int kind, const char *gift, int e102_sound,
                       const char *after)
{
    waiting(kind);
    touch(WORK->collision, &players[1].task);
    item_kinds[kind].give(WORK);
    CHECK_LOG("%ssound %d;%s", gift, SE_ITEM, after);
    character = CHARACTER_E102;
    item_kinds[kind].give(WORK);
    CHECK_LOG("%ssound %d;sound %d;%s", gift, e102_sound, SE_ITEM, after);
    WORK->mode = ITEM_BOX_INIT;
}

TEST(each_item_gives_its_own)
{
    check_gift(ITEM_SPEED_UP, "speed up 1;", 1197, "");
    check_gift(ITEM_INVINCIBLE, "invincible 0;", 1196, "");
    check_gift(ITEM_5RING, "rings 5;", 1196, "");
    check_gift(ITEM_10RING, "rings 10;", 1196, "");
    check_gift(ITEM_BARRIER, "barrier 0;", 1196, "");
    check_gift(ITEM_1UP, "lives 1;", 1196, "");
    check_gift(ITEM_EXPLOSION, "", 1196, "blast;");
    check_gift(ITEM_MAGNETIC_BARRIER, "magnetic 0;", 1196, "");
}

TEST(a_shots_speed_up_goes_to_the_shooter)
{
    waiting(ITEM_SPEED_UP);
    touch(WORK->collision, &players[1].task);
    shooter = PLAYER(0);
    item_give_speed_up(WORK);
    CHECK_LOG("speed up 0;sound %d;", SE_ITEM);
}

TEST(random_rings_come_in_six_counts)
{
    static const int counts[6] = {1, 5, 10, 15, 20, 40};
    int i;

    waiting(ITEM_RANDOMRING);
    for (i = 0; i < 6; i++) {
        next_random = (0x8000 * i / 6) + 1;
        item_kinds[ITEM_RANDOMRING].give(WORK);
        CHECK_LOG("rings %d;sound %d;", counts[i], SE_ITEM);
        CHECK_INT(item_rings_given, counts[i]);
    }
    next_random = 0x7fff;
    character = CHARACTER_E102;
    item_kinds[ITEM_RANDOMRING].give(WORK);
    CHECK_LOG("rings 40;sound 1196;sound %d;", SE_ITEM);
}
