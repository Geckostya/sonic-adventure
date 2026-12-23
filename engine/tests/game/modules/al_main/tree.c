/* modules/al_main/tree.c: the gardens' trees and their fruit */
#include "check.h"

#include "dice.h"

#define rand() dice()
#include "al_main/tree.c"
#undef rand

#include "src/object/objects.h"

Sint16 alife_fruit_count;
static struct tree_motion tree;
static struct lockon_target record;
static struct alife_entry entry, chao_entry, tool_entry;
static struct collision_work collision;
static struct collision_shape shapes[3];
static struct unit chao_unit, tool_unit;
static Float shown_frame;
static int bounces, removed;
static Bool landed;

void draw_action(NJS_ACTION *action, Float frame)
{
    note_draw(action);
    shown_frame = frame;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(se, SE_BOUNCE);
    CHECK_INT(volume, -20);
    bounces++;
    return 0;
}

void alife_entry_remove(struct alife_entry *gone)
{
    CHECK_PTR(gone, &entry);
    removed++;
}

Bool alife_entry_add(struct task *task, Uint16 category, Uint16 kind,
                     Float radius)
{
    say("entry %d %d %g;", category, kind, radius);
    task->extra = &entry;
    return TRUE;
}

void enemy_collide(struct task_work *work, struct lockon_target *target)
{
    target->flags &= ~ENEMY_ON_GROUND;
    if (landed) {
        target->flags |= ENEMY_ON_GROUND;
    }
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    return &record;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 way = to - from;

    return way > step ? from + step : way < -step ? from - step : to;
}

/* a bare tree at rest at 10, 20, 30 */
static void begin(void)
{
    world_begin();
    memset(&tree, 0, sizeof tree);
    memset(&entry, 0, sizeof entry);
    memset(&record, 0, sizeof record);
    SELF->motion = (struct task_motion *)&tree;
    SELF->extra = &entry;
    WORK->flags = 0;
    WORK->timer = 0;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    place(&WORK->scl, 0.0F, 0.0F, 0.0F);
    tree.wait_0 = tree.wait_1 = 1000;
    VARS(WORK)->frame = 4.0F;
    VARS(WORK)->swing = 0.0F;
    alife_fruit_count = 0;
    draws = 0;
    world_log[0] = 0;
    DICE(0.5);
}

static void step_tree(void)
{
    draws = 0;
    garden_tree_step(SELF);
}

/* a shake, whose push on the 17th step swings the tree */
static void shake(void)
{
    WORK->timer = 16;
    place(&tree.shake, 1.0F, 0.0F, 0.0F);
    step_tree();
}

TEST(a_tree_starts_with_fruit_at_even_odds)
{
    begin();
    DICE(0.25, 0.5, 0.0, 0.99, 0.49, 0.75, 0.5);
    garden_tree_init(SELF);
    CHECK_LOG("entry %d %d 10;", ALIFE_PLACES, ALIFE_TREE);
    CHECK_INT(tree.wait_0, 3000);
    CHECK_INT(tree.wait_1, 6000);
    CHECK_INT(tree.shakes_0, 3);
    CHECK_INT(tree.shakes_1, 9);
    CHECK_INT(WORK->flags, TREE_FRUIT_0);
    CHECK_FLOAT(WORK->scl.x, 0.75F);
    CHECK_FLOAT(WORK->scl.z, 0.0F);
    CHECK_INT(garden_tree_shapes[0].levels & SHAPE_GUARD, SHAPE_GUARD);
    CHECK_INT(garden_tree_shapes[1].levels & SHAPE_GUARD, SHAPE_GUARD);
    CHECK_INT(stub_calls("carry_set_kind"), 1);
    CHECK_PTR(SELF->step, garden_tree_step);
    CHECK_PTR(SELF->draw, garden_tree_draw);
    SELF->destructor(SELF);
    CHECK_INT(removed, 1);
}

TEST(a_shake_counts_on_its_seventeenth_step)
{
    int i;

    begin();
    place(&tree.shake, 0.0F, 0.0F, 0.6F);
    for (i = 0; i < 16; i++) {
        step_tree();
    }
    CHECK_LOG("%s", "");
    CHECK_FLOAT(VARS(WORK)->frame, 4.0F);
    step_tree();
    CHECK_LOG("sound %d;", SE_SHAKE);
    CHECK_NEAR(VARS(WORK)->frame, 4.195F, 1e-5F);
    CHECK_INT(WORK->timer, 0);
    place(&tree.shake, 0.0F, 0.0F, 0.5F);
    for (i = 0; i < 40; i++) {
        step_tree();
    }
    CHECK_LOG("%s", "");
    CHECK_INT(WORK->timer, 0);
}

TEST(a_swinging_tree_swings_harder)
{
    begin();
    VARS(WORK)->swing = 0.5F;
    shake();
    CHECK_NEAR(VARS(WORK)->swing, 1.5F * 0.975F, 1e-5F);
    VARS(WORK)->frame = 4.0F;
    VARS(WORK)->swing = 1.0F;
    shake();
    CHECK_NEAR(VARS(WORK)->swing, 1.95F, 1e-5F);
    VARS(WORK)->frame = 4.0F;
    VARS(WORK)->swing = -1.0F;
    shake();
    CHECK_NEAR(VARS(WORK)->swing, -1.95F, 1e-5F);
    VARS(WORK)->frame = 0.5F;
    VARS(WORK)->swing = -3.0F;
    tree.shake.x = 0.0F;
    step_tree();
    CHECK_FLOAT(VARS(WORK)->frame, 0.0F);
    VARS(WORK)->frame = 7.5F;
    VARS(WORK)->swing = 3.0F;
    step_tree();
    CHECK_FLOAT(VARS(WORK)->frame, 8.0F);
}

TEST(fruit_grows_and_wakes_on_a_bare_branch)
{
    begin();
    WORK->flags = TREE_FRUIT_0;
    WORK->scl.x = 0.5F;
    tree.wait_1 = 1;
    step_tree();
    CHECK_FLOAT(WORK->scl.x, 0.5F + 1.0F / 12000.0F);
    CHECK_INT(WORK->flags & TREE_FRUIT_1, 0);
    step_tree();
    CHECK_INT(WORK->flags & TREE_FRUIT_1, TREE_FRUIT_1);
    CHECK_INT(tree.wait_1, 6000);
    WORK->scl.x = WORK->scl.z = 0.99999F;
    step_tree();
    CHECK_FLOAT(WORK->scl.x, 1.0F);
    CHECK_FLOAT(WORK->scl.z, 1.0F);
}

/* with the garden full as its wait runs out, a branch waits 2^32 more */
TEST(a_full_garden_leaves_a_branch_bare)
{
    begin();
    tree.wait_0 = tree.wait_1 = 0;
    alife_fruit_count = 10;
    step_tree();
    CHECK_INT(WORK->flags, 0);
    CHECK_INT(tree.wait_0, -1);
    CHECK_INT(tree.wait_1, -1);
    alife_fruit_count = 0;
    step_tree();
    CHECK_INT(WORK->flags, 0);
    begin();
    tree.wait_0 = 0;
    alife_fruit_count = 9;
    step_tree();
    CHECK_INT(WORK->flags, TREE_FRUIT_0);
}

TEST(ripe_fruit_falls_past_its_last_shake)
{
    struct task *fruit;

    begin();
    WORK->flags = TREE_FRUIT_0 | TREE_FRUIT_1;
    WORK->scl.x = 0.99F;
    WORK->scl.z = 0.9F; /* unripe */
    tree.shakes_0 = 1;
    tree.shakes_1 = 0;
    shake();
    CHECK_INT(tree.shakes_0, 0);
    CHECK_INT(made, 1);
    DICE(0.5, 0.75, 0.25);
    shake();
    CHECK_INT(made, 2);
    CHECK_INT(WORK->flags, TREE_FRUIT_1);
    CHECK_FLOAT(WORK->scl.x, 0.0F);
    CHECK_INT(tree.shakes_0, 6);
    CHECK_INT(tree.shakes_1, 0);
    fruit = &MADE(0)->task;
    CHECK_VEC(record.motion.speed, 0.25F, 0.1F, -0.25F, 1e-6F);
    CHECK_INT(FRUIT_KIND(fruit->work), FRUIT_OF_TREE);
    CHECK_INT(fruit->work->mode, FRUIT_FALL);
    /* leaning 6 degrees toward the push, along x */
    CHECK_NEAR(fruit->work->pos.x, 10.0F + 28.32F * sinf(6 * 3.14159265F / 180),
               0.02F);
    CHECK_NEAR(fruit->work->pos.y, 20.0F + 28.32F * cosf(6 * 3.14159265F / 180),
               0.02F);
    CHECK_NEAR(fruit->work->pos.z, 31.0F, 0.02F);
    CHECK_POPPED();
}

TEST(branch_1_s_fruit_falls_from_its_own_side)
{
    struct task *fruit;

    begin();
    WORK->flags = TREE_FRUIT_1;
    WORK->scl.z = 0.99F;
    WORK->ang.y = 0x3000; /* the branch's 0x5000 more makes a half turn */
    shake();
    CHECK_INT(made, 2);
    CHECK_INT(tree.shakes_1, 7);
    fruit = &MADE(0)->task;
    CHECK_NEAR(fruit->work->pos.z, 29.0F, 0.02F);
    CHECK_NEAR(fruit->work->pos.y, 20.0F + 27.3F * cosf(6 * 3.14159265F / 180),
               0.02F);
}

TEST(a_held_ripener_ripens)
{
    begin();
    memset(&tool_entry, 0, sizeof tool_entry);
    unit_init(&tool_unit);
    tool_entry.task = &tool_unit.task;
    tool_entry.kind = ALIFE_RIPENER;
    WORK->flags = TREE_FRUIT_0 | TREE_FRUIT_1;
    entry.flags = ENTRY_TOUCHING;
    entry.hits[0] = &chao_entry;
    entry.hits[1] = entry.hits[2] = &tool_entry;
    entry.hit_count = 3;
    step_tree();
    CHECK_FLOAT(WORK->scl.x, 1.0F / 12000.0F);
    tool_unit.body.work.flags = CARRY_HELD;
    WORK->scl.x = WORK->scl.z = 0.0F;
    step_tree(); /* the first alone counts */
    CHECK_NEAR(WORK->scl.x, 0.001F + 1.0F / 12000.0F, 1e-7F);
    CHECK_NEAR(WORK->scl.z, 0.001F + 1.0F / 12000.0F, 1e-7F);
    entry.flags = 0;
    WORK->scl.x = 0.0F;
    step_tree();
    CHECK_FLOAT(WORK->scl.x, 1.0F / 12000.0F);
}

/* the model of each branch's fruit, by the growth of each */
static void looks(void (*show)(struct task *), Float growth_0, Float growth_1,
                  void *model_0, void *model_1)
{
    begin();
    WORK->flags = TREE_FRUIT_0 | TREE_FRUIT_1;
    WORK->scl.x = growth_0;
    WORK->scl.z = growth_1;
    show(SELF);
    CHECK_INT(draws, 3);
    CHECK_PTR(drawn[0].what, &garden_tree_action);
    CHECK_PTR(drawn[1].what, model_0);
    CHECK_PTR(drawn[2].what, model_1);
    CHECK_POPPED();
}

TEST(fruit_shows_its_growth)
{
    looks(garden_tree_step, 0.4F, 0.6F, &tree_fruit_stage_0,
          &tree_fruit_stage_1);
    looks(garden_tree_step, 0.7F, 0.9F, &tree_fruit_stage_1,
          &tree_fruit_stage_2);
    looks(garden_tree_step, 0.9F, 0.99F, &tree_fruit_stage_2, &tree_fruit_ripe);
    looks(garden_tree_step, 0.99F, 0.4F, &tree_fruit_ripe, &tree_fruit_stage_0);
    looks(garden_tree_draw, 0.4F, 0.4F, &tree_fruit_stage_0,
          &tree_fruit_stage_0);
    looks(garden_tree_draw, 0.7F, 0.6F, &tree_fruit_stage_1,
          &tree_fruit_stage_1);
    looks(garden_tree_draw, 0.9F, 0.9F, &tree_fruit_stage_2,
          &tree_fruit_stage_2);
    looks(garden_tree_draw, 0.99F, 0.99F, &tree_fruit_ripe, &tree_fruit_ripe);
}

/* drawn without a step, branch 1's fruit past 0.5 looks as branch 0's */
TEST(a_paused_tree_shows_branch_1_by_branch_0_s_growth)
{
    looks(garden_tree_draw, 0.2F, 0.99F, &tree_fruit_stage_0,
          &tree_fruit_stage_1);
    looks(garden_tree_draw, 0.99F, 0.6F, &tree_fruit_ripe, &tree_fruit_ripe);
}

TEST(both_draws_place_the_tree_alike)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        WORK->ang.y = 0x4000;
        WORK->flags = TREE_FRUIT_0;
        WORK->scl.x = 0.5F;
        place(&tree.shake, 0.0F, 0.0F, 1.0F);
        (i ? garden_tree_draw : garden_tree_step)(SELF);
        CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-5F);
        CHECK_VEC(drawn[0].y, 0.0F, 0.99452F, 0.10453F, 1e-3F);
        CHECK_VEC(drawn[0].x, 0.0F, 0.10453F, -0.99452F, 1e-3F);
        CHECK_FLOAT(shown_frame, 4.0F);
        CHECK_VEC(drawn[1].at, 11.75F, 20.0F + 28.1648F, 30.0F + 2.9602F,
                  2e-3F);
        CHECK_NEAR(njScalor(&drawn[1].x), 0.5F, 1e-3F);
    }
}

/* a fruit at 10, 20, 30, of the kind a tree drops */
static void begin_fruit(int mode)
{
    begin();
    SELF->motion = &record.motion;
    memset(&chao_entry, 0, sizeof chao_entry);
    memset(shapes, 0, sizeof shapes);
    memset(&collision, 0, sizeof collision);
    collision.shapes = shapes;
    WORK->collision = &collision;
    WORK->mode = mode;
    WORK->submode = 0;
    WORK->tick = FRUIT_OF_TREE;
    WORK->scl.x = 1.0F;
    alife_fruit_scales[FRUIT_OF_TREE] = 2.0F;
    unit_init(&chao_unit);
    chao_entry.task = &chao_unit.task;
    chao_unit.body.work.ang.y = 0x3000;
    landed = FALSE;
    registers = bounces = removed = 0;
}

static void step_fruit(int count)
{
    while (count--) {
        fruit_step(SELF);
    }
}

TEST(a_fruit_starts_falling)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {4.0F, 5.0F, 6.0F};
    struct task *task;

    begin();
    alife_fruit_create(&pos, &speed, 3);
    task = &MADE(0)->task;
    CHECK_PTR(task->motion, &record.motion);
    CHECK_VEC(task->work->pos, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_VEC(record.motion.speed, 4.0F, 5.0F, 6.0F, 0.0F);
    world_log[0] = 0;
    task->step(task);
    CHECK_LOG("entry %d %d 3;", ALIFE_PLACES, ALIFE_FRUIT);
    CHECK_INT(alife_fruit_count, 1);
    CHECK_INT(task->work->collision->count, 3);
    CHECK_INT(task->work->collision->flags & COLLISION_TARGET, 0);
    CHECK_FLOAT(task->work->scl.x, 1.0F);
    CHECK_INT(record.flags, ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW);
    task->destructor(task);
    CHECK_INT(alife_fruit_count, 0);
    task->destructor(task);
    CHECK_INT(alife_fruit_count, 0);
}

TEST(a_fruit_falls_and_bounces)
{
    begin_fruit(FRUIT_FALL);
    shapes[2].flags = SHAPE_OFF;
    entry.flags = ENTRY_LET_GO | ENTRY_HELD;
    place(&record.motion.speed, 1.0F, 0.0F, 2.0F);
    record.motion.accel.x = 1.0F;
    step_fruit(1);
    CHECK_VEC(WORK->pos, 12.0F, 19.95F, 32.0F, 1e-5F);
    CHECK_FLOAT(record.motion.accel.x, 0.0F);
    CHECK_INT(shapes[2].flags & SHAPE_OFF, 0);
    CHECK_INT(entry.flags, 0);
    CHECK_INT(registers, 1);
    CHECK_INT(bounces, 0);
    landed = TRUE;
    step_fruit(1);
    CHECK_INT(bounces, 1);
    CHECK_VEC(record.motion.speed, 1.4F, -0.1F, 1.4F, 1e-5F);
    place(&record.motion.speed, 0.1F, 0.0F, 0.1F);
    WORK->flags |= COLLISION_ON_TOP;
    step_fruit(1);
    CHECK_INT(bounces, 2);
    CHECK_FLOAT(record.motion.speed.y, 0.0F);
    CHECK_INT(shapes[2].flags & SHAPE_OFF, SHAPE_OFF);
    WORK->timer = 6;
    step_fruit(1);
    CHECK_INT(bounces, 2);
    CHECK_INT(registers, 4);
}

TEST(hands_take_it_as_it_falls)
{
    begin_fruit(FRUIT_FALL);
    WORK->flags = CARRY_HELD;
    step_fruit(1);
    CHECK_INT(WORK->mode, FRUIT_HELD);
    CHECK_INT(registers, 0);
    begin_fruit(FRUIT_FALL);
    WORK->flags = CARRY_HELD;
    WORK->submode = 1;
    entry.flags = ENTRY_HELD;
    step_fruit(1);
    CHECK_INT(WORK->mode, FRUIT_EATEN);
}

TEST(held_it_turns_with_the_player)
{
    begin_fruit(FRUIT_HELD);
    WORK->flags = CARRY_HELD;
    WORK->ang.y = 0x500;
    PLAYER(0)->ang.y = 0x1000;
    PLAYER(0)->flags = PLAYER_HOLDING;
    entry.held = &chao_entry;
    their_records[0].held = SELF;
    step_fruit(1);
    CHECK_PTR(entry.held, NULL);
    /* the turn it keeps is its own from minus the player's, taken away */
    CHECK_INT((Uint16)WORK->ang.y, (Uint16)(-0x1000 - 0x1500));
    PLAYER(0)->ang.y = 0x1800;
    step_fruit(1);
    CHECK_INT((Uint16)WORK->ang.y, (Uint16)(-0x1800 - 0x1500));
    entry.flags = ENTRY_HELD;
    step_fruit(1);
    CHECK_INT(WORK->mode, FRUIT_EATEN);
    CHECK_INT(PLAYER(0)->flags, 0);
    CHECK_PTR(their_records[0].held, NULL);
    CHECK_INT(WORK->flags, 0);
    begin_fruit(FRUIT_HELD);
    step_fruit(1);
    CHECK_INT(WORK->mode, FRUIT_FALL);
}

TEST(four_bites_finish_it)
{
    int i;

    begin_fruit(FRUIT_EATEN);
    entry.flags = ENTRY_HELD;
    entry.held = &chao_entry;
    chao_entry.held = &entry;
    step_fruit(1);
    CHECK_INT(WORK->ang.y, 0x6000);
    for (i = 1; i <= 4; i++) {
        CHECK_INT(WORK->submode, 1);
        entry.flags |= ENTRY_LET_GO;
        step_fruit(1);
        CHECK_FLOAT(WORK->scl.x, 1.0F - i * 0.25F);
        CHECK_INT(entry.flags, ENTRY_HELD);
    }
    CHECK_INT(chao_entry.flags, 0);
    step_fruit(1);
    CHECK_INT(chao_entry.flags, ENTRY_LET_GO);
    CHECK_LOG("%s", "");
    step_fruit(1);
    CHECK_PTR(chao_entry.held, NULL);
    CHECK_INT(removed, 1);
    CHECK_LOG("kill;");
}

TEST(a_chao_lets_it_go)
{
    begin_fruit(FRUIT_EATEN);
    entry.flags = ENTRY_LET_GO;
    step_fruit(1);
    CHECK_INT(WORK->mode, FRUIT_FALL);
    CHECK_INT(entry.flags, 0);
    begin_fruit(FRUIT_EATEN);
    entry.flags = ENTRY_HELD;
    entry.held = &chao_entry;
    step_fruit(1);
    entry.held = NULL;
    step_fruit(1);
    CHECK_INT(WORK->mode, FRUIT_FALL);
    CHECK_INT(entry.flags, 0);
}

TEST(at_rest_it_turns_onto_its_side)
{
    begin_fruit(FRUIT_REST);
    WORK->ang.z = 0x200;
    entry.flags = ENTRY_HITTING;
    step_fruit(1);
    CHECK_INT(WORK->ang.x, 0x400);
    CHECK_INT(WORK->ang.z, 0);
    CHECK_INT(entry.flags, 0);
    CHECK_INT(registers, 1);
    step_fruit(20);
    CHECK_INT(WORK->ang.x, 0x4000);
    CHECK_INT(WORK->mode, FRUIT_REST);
    collision.flags = COLLISION_PUSHED;
    step_fruit(1);
    CHECK_INT(WORK->mode, FRUIT_FALL);
    begin_fruit(FRUIT_REST);
    WORK->flags = CARRY_HELD;
    step_fruit(1);
    CHECK_INT(WORK->mode, FRUIT_HELD);
    begin_fruit(FRUIT_REST);
    entry.flags = ENTRY_HELD;
    step_fruit(1);
    CHECK_INT(WORK->mode, FRUIT_EATEN);
}

TEST(a_fruit_shows_at_its_size)
{
    begin_fruit(FRUIT_REST);
    WORK->ang.y = 0x4000;
    WORK->scl.x = 0.5F;
    fruit_draw(SELF);
    CHECK_PTR(drawn[0].what, &tree_fruit_ripe);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-5F);
    WORK->flags = CARRY_HELD;
    fruit_draw(SELF);
    CHECK_FLOAT(drawn[1].at.y, 21.2F);
    CHECK_POPPED();
    out_of_view = TRUE;
    fruit_draw(SELF);
    CHECK_INT(draws, 2);
}

TEST(a_flower_does_nothing)
{
    begin();
    WORK->mode = 0;
    garden_flower_step(SELF);
    CHECK_INT(WORK->mode, 1);
    garden_flower_step(SELF);
    CHECK_INT(WORK->mode, 1);
    WORK->mode = 2;
    garden_flower_step(SELF);
    CHECK_INT(WORK->mode, 2);
    CHECK_LOG("%s", "");
}
