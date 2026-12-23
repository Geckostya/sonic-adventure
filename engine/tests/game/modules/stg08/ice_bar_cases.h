/* the tests Ice Cap's two ice bars share. include it after the game's file
 * and BAR(name), which gives the file's own name for a function or a table.
 * the game's file takes njSetConstantMaterial as set_material */
#ifndef TESTS_GAME_STG08_ICE_BAR_CASES_H
#define TESTS_GAME_STG08_ICE_BAR_CASES_H

#include <stdlib.h>

#define CHILD_FLAGS TASK_WORK
#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define ROW CHILD(0)
#define POOL (VARS(ROW)->chips)
#define ITS_BLOCK(i) (VARS(ROW)->blocks[i])

static NJS_MATRIX stack[16];
static struct task_work camera;
static struct collision_work toucher;
static Bool editing, on;
static int held, destroyed, splashes, mists, shortages, labels, shown_count;
static int block_draws, chip_draws, glints, glint_frame, untimed, turned_off;
static NJS_POINT3 splash_at[64], mist_at[2], block_at, chip_at, chip_side;
static Angle splash_turn[64];
static Float glint_alpha;

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

Bool switch_is_on(Uint32 id)
{
    CHECK_INT((int)id, ICE_BAR_SWITCH);
    return on;
}

void switch_set(Uint32 id, Bool to)
{
    CHECK_INT((int)id, ICE_BAR_SWITCH);
    CHECK_INT(to, FALSE);
    on = FALSE;
    turned_off++;
}

void *heap_alloc(int size)
{
    void *block;

    if (no_memory) {
        return NULL;
    }
    block = malloc((size_t)size);
    CHECK(block != NULL);
    memset(block, 0x55, (size_t)size);
    held++;
    return block;
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    held--;
    free(block);
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    task->parent = parent;
    return task;
}

void task_destroy(struct task *task)
{
    destroyed++;
    if (task->destructor != NULL) {
        task->destructor(task);
    }
    task->step = task_destroy;
}

void task_destroy_children(struct task *task)
{
    int i;

    for (i = 0; i < made; i++) {
        if (children[i].task.parent == task &&
            children[i].task.step != task_destroy) {
            task_destroy(&children[i].task);
        }
    }
}

void task_step_children(struct task *task)
{
    int i;

    for (i = 0; i < made; i++) {
        if (children[i].task.parent == task &&
            children[i].task.step != task_destroy) {
            STEP_CHILD(i);
        }
    }
}

void icecap_splash_create(NJS_POINT3 *pos, Angle ang, Float size)
{
    CHECK_FLOAT(size, 4.0F);
    CHECK(splashes < 64);
    splash_at[splashes] = *pos;
    splash_turn[splashes++] = ang;
}

void snow_create_from(struct dust_params *params)
{
    CHECK_PTR(params, &BAR(mist));
    CHECK_FLOAT(params->scale, 0.04F);
    mist_at[mists++ & 1] = params->pos;
}

int debug_print(Int loc, const char *format, ...)
{
    va_list list;

    (void)loc;
    labels++;
    if (strstr(format, "%d") != NULL) {
        va_start(list, format);
        shown_count = va_arg(list, int);
        va_end(list);
    }
    return 0;
}

void njPrintC(Int loc, const char *text)
{
    (void)loc;
    CHECK_STR(text, "Memory shortage");
    shortages++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

void draw_model(NJS_MODEL *model)
{
    CHECK_INT(untimed, 1);
    if (model == &ice_bar_block_model) {
        block_at = placed(0.0F, 0.0F, 0.0F);
        block_draws++;
    } else {
        CHECK_PTR(model, &ice_bar_chip_model);
        chip_at = placed(0.0F, 0.0F, 0.0F);
        chip_side = placed(1.0F, 0.0F, 0.0F);
        chip_draws++;
    }
}

void njColorBlendingMode(Int target, Int mode)
{
    CHECK_INT(mode, target == NJD_SOURCE_COLOR ? NJD_COLOR_BLENDING_SRCALPHA
                                               : NJD_COLOR_BLENDING_ONE);
}

static void set_material(NJS_ARGB *material)
{
    glint_alpha = material->a;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK_PTR(sprite, &BAR(glint_sprite));
    CHECK_INT((int)attr,
              NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR | NJD_SPRITE_ANGLE);
    CHECK_FLOAT(glint_alpha, 0.2F);
    glint_frame = n;
    glints++;
}

/* a bar of count blocks at 10, 20 and 30, stepped once */
static void begin(int count)
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&camera, 0, sizeof camera);
    camera_work = &camera;
    editing = on = FALSE;
    held = destroyed = splashes = mists = shortages = labels = 0;
    shown_count = block_draws = chip_draws = glints = untimed = 0;
    turned_off = 0;
    frame_step = 0;
    frame_later_draws = 0;
    task_create(TASK_WORK, 2, BAR(step));
    ROW->pos.x = 10.0F;
    ROW->pos.y = 20.0F;
    ROW->pos.z = 30.0F;
    ROW->scl.x = (Float)count;
    STEP_CHILD(0);
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* a bar with every block up, and settled */
static void begin_risen(int count)
{
    begin(count);
    on = TRUE;
    run((count * 2) + 8);
}

static void end(void)
{
    children[0].task.destructor(&children[0].task);
    CHECK_INT(held, 0);
}

TEST(it_has_one_to_fifty_blocks)
{
    static const int counts[][2] = {{-3, 1}, {0, 1},   {1, 1},
                                    {7, 7},  {50, 50}, {51, 50}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(counts[i][0]);
        CHECK_INT(VARS(ROW)->count, counts[i][1]);
        CHECK_PTR(ITS_BLOCK(counts[i][1] - 1), NULL);
        CHECK_INT(held, 2);
        CHECK_INT(ROW->mode, ICE_BAR_RUN);
        end();
    }
}

TEST(it_waits_for_its_switch)
{
    begin(3);
    run(100);
    CHECK_INT(splashes, 0);
    CHECK_INT(made, 1);
    end();
}

TEST(splashes_run_along_and_blocks_follow)
{
    begin(3);
    on = TRUE;
    run(1);
    CHECK_INT(splashes, 0);
    run(1);
    CHECK_INT(splashes, 1);
    CHECK_AT(splash_at[0], 25.0F, 20.0F, 30.0F);
    CHECK_INT(splash_turn[0], 0x2000);
    run(6);
    CHECK_INT(splashes, 3);
    CHECK_AT(splash_at[2], 85.0F, 20.0F, 30.0F);
    CHECK_INT(splash_turn[2], 0xa000);
    CHECK_INT(made, 1);
    run(1);
    CHECK_INT(made, 2);
    run(1);
    CHECK_INT(made, 2);
    run(1);
    CHECK_INT(made, 3);
    run(2);
    CHECK_INT(made, 4);
    CHECK_AT(ITS_BLOCK(2)->work->pos, 70.0F, 20.0F, 30.0F);
    run(100);
    CHECK_INT(made, 4);
    CHECK_INT(splashes, 3);
    CHECK_INT(ROW->timer, 56);
    end();
}

TEST(a_turned_bar_rises_along_itself)
{
    begin(2);
    ROW->ang.y = 0x4000;
    on = TRUE;
    run(12);
    CHECK_AT(splash_at[1], 10.0F, 20.0F, -15.0F);
    CHECK_AT(ITS_BLOCK(1)->work->pos, 10.0F, 20.0F, 0.0F);
    CHECK_INT(ITS_BLOCK(1)->work->ang.y, 0x4000);
    end();
    begin(2);
    ROW->ang.z = 0x4000;
    on = TRUE;
    run(12);
    CHECK_AT(ITS_BLOCK(1)->work->pos, 10.0F, 50.0F, 30.0F);
    CHECK_INT(children[2].shapes[0].ang.z, 0x4000);
    end();
}

TEST(the_switch_takes_it_down)
{
    begin_risen(3);
    CHECK_INT(held, 5);
    on = FALSE;
    run(1);
    CHECK_INT(destroyed, 3);
    CHECK_INT(held, 2);
    CHECK_PTR(ITS_BLOCK(0), NULL);
    CHECK_INT(ICE_BAR_RISING(ROW), FALSE);
    on = TRUE; /* and up again */
    run(9);
    CHECK_INT(made, 5);
    end();
}

TEST(a_block_stands_for_thirty_seconds)
{
    begin_risen(1);
    run(898);
    CHECK_INT(BLOCK_SHAKING(ITS_BLOCK(0)->work), FALSE);
    CHECK_INT(BLOCK_TIMER(ITS_BLOCK(0)->work), 899);
    run(1);
    CHECK_INT(BLOCK_SHAKING(ITS_BLOCK(0)->work), TRUE);
    end();
}

/* touch block i */
static void touch(int i)
{
    children[1 + i].collision.hit = &toucher;
    children[1 + i].collision.flags |= COLLISION_HIT;
    run(1);
    children[1 + i].collision.flags &= ~COLLISION_HIT;
}

TEST(a_touch_shakes_it_down)
{
    struct task_work *block;

    begin_risen(1);
    block = ITS_BLOCK(0)->work;
    touch(0);
    CHECK_INT(BLOCK_SHAKING(block), TRUE);
    CHECK_INT(BLOCK_TIMER(block), 0);
    run(150);
    CHECK_FLOAT(block->pos.y, 20.0F);
    run(1);
    CHECK_FLOAT(block->pos.y, 18.0F); /* as far as it had sunk */
    run(1);
    CHECK_FLOAT(block->pos.y, 18.0F);
    run(2);
    CHECK_NEAR(block->pos.y, 17.4F, 1e-3F);
    run(46);
    CHECK_NEAR(block->pos.y, 18.0F - 235.2F, 1e-2F);
    CHECK_INT(BLOCK(block)->fall->ang.x, 0);
    CHECK_INT(BLOCK(block)->fall->ang.z, -256 * 49);
    CHECK_INT(block->mode, BLOCK_RUN);
    run(1);
    CHECK_INT(block->mode, BLOCK_GONE);
    CHECK_INT(turned_off, 0);
    run(1); /* the last is gone, so the bar may rise again */
    CHECK_INT(turned_off, 1);
    CHECK_PTR(ITS_BLOCK(0)->work, block);
    run(1);
    CHECK_PTR(ITS_BLOCK(0), NULL);
    end();
}

TEST(a_shake_spreads_to_its_neighbors)
{
    int i;

    begin_risen(4);
    touch(1);
    run(131);
    CHECK_INT(BLOCK_TIMER(ITS_BLOCK(1)->work), 131);
    CHECK_INT(BLOCK_SHAKING(ITS_BLOCK(0)->work), FALSE);
    CHECK_INT(BLOCK_SHAKING(ITS_BLOCK(2)->work), FALSE);
    run(1);
    CHECK_INT(BLOCK_SHAKING(ITS_BLOCK(0)->work), TRUE);
    CHECK_INT(BLOCK_SHAKING(ITS_BLOCK(2)->work), TRUE);
    CHECK_INT(BLOCK_SHAKING(ITS_BLOCK(3)->work), FALSE);
    run(400);
    CHECK_INT(turned_off, 1);
    for (i = 0; i < 4; i++) {
        CHECK_PTR(ITS_BLOCK(i), NULL);
    }
    end();
}

static int count_chips(struct BAR(chip) * chip)
{
    int count = 0;

    for (; chip != NULL; chip = chip->next) {
        count++;
    }
    return count;
}

TEST(a_shaking_block_throws_chips)
{
    struct BAR(chip) * chip;

    begin_risen(1);
    CHECK_INT(count_chips(POOL->free), 300);
    touch(0);
    run(1);
    chip = POOL->flying;
    CHECK_INT(count_chips(chip), 2);
    CHECK_AT(chip->pos, 25.0F, 17.0F, 22.0F);
    CHECK_AT(chip->speed, 0.0F, -0.15F, -0.3F);
    CHECK_AT(chip->next->pos, 25.0F, 17.0F, 38.0F);
    CHECK_AT(chip->next->speed, 0.0F, -0.15F, 0.3F);
    CHECK_NEAR(chip->scale, 1.5F, 1e-5F);
    run(1);
    CHECK_INT(count_chips(POOL->flying), 4);
    CHECK_AT(chip->pos, 25.0F, 16.85F, 21.7F);
    CHECK_NEAR(chip->speed.y, (-0.15F - CHIP_GRAVITY) * 0.86F, 1e-3F);
    CHECK_NEAR(chip->speed.z, -0.3F * 0.86F, 1e-3F);
    run(37);
    CHECK_INT(count_chips(POOL->flying), 78);
    run(5);
    CHECK_INT(count_chips(POOL->flying), 80);
    run(17);
    CHECK_INT(chip->life, 60);
    CHECK_INT(count_chips(POOL->flying), 80);
    run(1);
    CHECK_INT(count_chips(POOL->flying), 78);
    run(50);
    CHECK_INT(count_chips(POOL->flying), 0);
    CHECK_INT(count_chips(POOL->free), 300);
    end();
}

TEST(the_pool_can_run_dry)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    int i;

    begin(1);
    for (i = 0; i < 305; i++) {
        BAR(chip_add)(&children[0].task, &pos, &pos, 1.0F);
    }
    CHECK_INT(count_chips(POOL->flying), 300);
    CHECK_PTR(POOL->free, NULL);
    POOL->flying->next->next->life = 60; /* one from within goes first */
    run(1);
    CHECK_INT(count_chips(POOL->flying), 299);
    CHECK_INT(count_chips(POOL->free), 1);
    end();
}

TEST(mist_comes_off_both_ends)
{
    begin_risen(1);
    touch(0);
    run(50);
    CHECK_INT(mists, 0);
    end();
    begin_risen(1);
    touch(0);
    roll_all(0.04F);
    run(200);
    CHECK_INT(mists, 200); /* two a step while it sinks */
    CHECK_AT(mist_at[0], 25.0F, 20.0F, 30.0F - 9.2F);
    CHECK_AT(mist_at[1], -5.0F, 20.0F, 30.0F - 9.2F);
    end();
}

TEST(a_block_draws_as_it_sinks_and_falls)
{
    struct task_work *block;

    begin_risen(1);
    block = ITS_BLOCK(0)->work;
    run(1);
    CHECK_AT(block_at, 10.0F, 20.0F, 30.0F);
    touch(0);
    BLOCK_TIMER(block) = 50;
    BLOCK(block)->shake = 0;
    ITS_BLOCK(0)->draw(ITS_BLOCK(0));
    CHECK_AT(block_at, 10.0F, 20.0F - 1.0F + 0.33F, 30.0F);
    BLOCK_TIMER(block) = 100;
    BLOCK(block)->shake = 0x8000;
    ITS_BLOCK(0)->draw(ITS_BLOCK(0));
    CHECK_AT(block_at, 10.0F, 18.0F, 29.6F);
    BLOCK_TIMER(block) = 150;
    ITS_BLOCK(0)->draw(ITS_BLOCK(0));
    CHECK_AT(block_at, 10.0F, 20.0F, 30.0F);
    block_draws = 0;
    frame_step = 1;
    ITS_BLOCK(0)->draw(ITS_BLOCK(0));
    CHECK_INT(block_draws, 0);
    frame_later_draws = 1;
    ITS_BLOCK(0)->draw(ITS_BLOCK(0));
    CHECK_INT(block_draws, 1);
    CHECK_INT(untimed, 0);
    end();
}

TEST(a_glint_turns_over_a_far_block)
{
    struct task_work *block;

    begin_risen(1);
    run(3);
    CHECK_INT(glints, 0);
    block = ITS_BLOCK(0)->work;
    block->pos.z = 99.5F;
    ITS_BLOCK(0)->draw(ITS_BLOCK(0));
    CHECK_INT(glints, 0);
    block->pos.z = 100.0F;
    BLOCK(block)->age = 39;
    ITS_BLOCK(0)->draw(ITS_BLOCK(0));
    CHECK_INT(glints, 1);
    CHECK_INT(glint_frame, 1);
    CHECK_FLOAT(glint_alpha, 0.0F); /* put back */
    end();
}

TEST(chips_shrink_as_they_fly)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

    begin(1);
    roll_all(0.0F); /* no turn at first */
    BAR(chip_add)(&children[0].task, &pos, &pos, 2.0F);
    children[0].task.draw(&children[0].task);
    CHECK_INT(chip_draws, 1);
    CHECK_AT(chip_at, 1.0F, 2.0F, 3.0F);
    CHECK_NEAR(chip_side.x, 3.0F, 1e-3F);
    POOL->flying->life = 45;
    children[0].task.draw(&children[0].task);
    CHECK_NEAR(chip_side.x, 1.5F, 1e-3F);
    frame_step = 1;
    children[0].task.draw(&children[0].task);
    CHECK_INT(chip_draws, 2);
    end();
}

TEST(the_editor_stands_every_block)
{
    begin(3);
    editing = TRUE;
    run(1);
    CHECK_INT(labels, 4);
    CHECK_INT(shown_count, 3);
    CHECK_INT(made, 4);
    CHECK_INT(block_draws, 3);
    CHECK_AT(CHILD(3)->pos, 70.0F, 20.0F, 30.0F);
    CHECK_PTR(CHILD(3)->collision, NULL);
    CHECK_INT(held, 5);
    ROW->scl.x = 2.0F;
    run(1); /* it makes the bar again */
    CHECK_INT(destroyed, 3);
    CHECK_INT(shown_count, 2);
    CHECK_INT(held, 4);
    CHECK_INT(registered, 0);
    end();
}

TEST(a_block_without_memory_says_so)
{
    begin(1);
    on = TRUE;
    run(8);
    no_memory = TRUE;
    run(1);
    CHECK_INT(shortages, 1);
    CHECK_PTR(children[1].task.destructor, NULL);
    CHECK_PTR(CHILD(1)->collision, NULL);
}

#endif
