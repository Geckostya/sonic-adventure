/* src/object/target.c: the targets E-102 shoots down */
#include <stdlib.h>

static int next_random;

static int test_rand(void)
{
    return next_random;
}

#include "check.h"

#define rand test_rand
#include "object/target.c"
#undef rand

#include "src/object/objects.h"

static int palette;
static int bombs;
static NJS_POINT3 bomb_at;

void *heap_calloc(int count, int size)
{
    CHECK_INT(count * size, sizeof(struct lockon_target));
    return calloc((size_t)count, (size_t)size);
}

void lockon_release(struct task *task)
{
    CHECK_INT(LOCKON_TARGET(task)->flags, LOCKON_HIT);
    say("release;");
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(scale, 0.35F);
    bomb_at = *pos;
    bombs++;
}

void draw_set_palette(int which)
{
    CHECK_INT(which, draws == 0 ? DRAW_PLAYER_PALETTE : 0);
    palette = which;
}

void target_blink_start(struct task *task)
{
}

static void begin(void)
{
    world_begin();
    target_start(SELF);
}

static void step(void)
{
    SELF->step(SELF);
}

TEST(a_target_starts_with_a_lock_on_and_a_blink)
{
    begin();
    CHECK(SELF->step == target_step);
    CHECK(SELF->draw == target_draw);
    CHECK_INT(WORK->collision->kind, COLLISION_ITEM);
    CHECK_INT(WORK->collision->count, 1);
    CHECK_FLOAT(WORK->collision->shapes[0].radius, 5.0F);
    CHECK(SELF->motion != &units[0].motion.motion);
    CHECK_PTR(SELF->child, &MADE(0)->task);
    CHECK(SELF->child->step == target_blink_start);
    CHECK_VEC(SELF->child->work->pos, 10.0F, 20.0F, 30.0F, 0.0F);
    no_tasks = TRUE;
    SELF->child = NULL;
    begin();
    CHECK_INT(target_count, 2);
}

TEST(a_standing_target_draws_and_registers)
{
    begin();
    step();
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &target_object);
    CHECK_INT(registers, 1);
    CHECK_INT(palette, 0);
    CHECK_LOG("step children;");
}

TEST(the_editor_only_labels_and_draws_it)
{
    begin();
    editing = TRUE;
    WORK->flags |= COLLISION_DAMAGED;
    step();
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 0);
    CHECK_INT(WORK->mode, TARGET_STAND);
    CHECK_LOG("print 19 <- ID;");
}

TEST(shot_it_bursts_for_30_steps)
{
    int i;

    begin();
    WORK->flags |= COLLISION_DAMAGED;
    step();
    CHECK_LOG("step children;release;destroy children;");
    CHECK_INT(WORK->mode, TARGET_BURST);
    CHECK(WORK->flags & TARGET_DOWN);
    /* it registers once more, and draws no more */
    CHECK_INT(registers, 1);
    CHECK_INT(draws, 0);
    next_random = 0x2000;
    for (i = 1; i < 30; i++) {
        step();
        CHECK_INT(bombs, i / 8);
        CHECK_INT(WORK->mode, TARGET_BURST);
    }
    CHECK_VEC(bomb_at, 13.0F, 23.0F, 33.0F, 1e-5F);
    step();
    CHECK_INT(WORK->mode, TARGET_GONE);
    step();
    CHECK_INT(bombs, 3);
    CHECK_INT(registers, 1);
    CHECK_INT(draws, 0);
    CHECK_LOG("");
}

TEST(it_draws_turned_in_view)
{
    begin();
    WORK->ang.z = 0x4000;
    target_draw(SELF);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 0.0F, 1.0F, 0.0F, 1e-4F);
    WORK->ang.z = 0;
    WORK->ang.x = 0x4000;
    draws = 0;
    target_draw(SELF);
    CHECK_VEC(drawn[0].y, 0.0F, 0.0F, 1.0F, 1e-4F);
    WORK->ang.x = 0;
    WORK->ang.y = 0x4000;
    draws = 0;
    target_draw(SELF);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-4F);
    CHECK_POPPED();
    out_of_view = TRUE;
    draws = 0;
    target_draw(SELF);
    CHECK_INT(draws, 0);
}

TEST(an_id_is_cleared_once_all_its_targets_are_down)
{
    static struct unit four[4];
    int i;

    world_begin();
    target_reset();
    CHECK(!target_cleared(0));
    for (i = 0; i < 4; i++) {
        unit_init(&four[i]);
        four[i].body.work.scl.x = (Float)(i / 2) + 0.5F;
        target_start(&four[i].task);
    }
    CHECK(!target_cleared(0));
    four[1].body.work.flags = TARGET_DOWN;
    CHECK(!target_cleared(0)); /* its first still stands */
    four[1].body.work.flags = 0;
    four[0].body.work.flags = TARGET_DOWN;
    CHECK(!target_cleared(0));
    four[1].body.work.flags = TARGET_DOWN;
    CHECK(target_cleared(0));
    CHECK(!target_cleared(1));
    CHECK(!target_cleared(2));
    four[3].body.work.flags = TARGET_DOWN;
    CHECK(!target_cleared(1));
    four[2].body.work.flags = TARGET_DOWN;
    CHECK(target_cleared(1));
    target_reset();
    CHECK(!target_cleared(0));
}
