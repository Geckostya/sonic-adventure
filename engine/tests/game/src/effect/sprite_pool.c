/* src/effect/sprite_pool.c: many sprites on one task */
#include "check.h"

#include <stdlib.h>

#include "effect/sprite_pool.c"

static struct task made;
static struct task_work made_work;
static struct sprite_frame frames[2];
static struct sprite_motion motion = {0.5F, 0.25F};
static int blocks, destroys;
static int fail_at; /* the allocation that fails, or 0 */
static Bool no_task;
static int drawn, ended;
static Float drawn_x[8];

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 4);
    if (no_task) {
        return NULL;
    }
    memset(&made, 0, sizeof made);
    made.work = &made_work;
    made.step = step;
    return &made;
}

void task_destroy(struct task *task)
{
    destroys++;
}

void *heap_alloc(int size)
{
    void *block;

    if (fail_at != 0 && --fail_at == 0) {
        return NULL;
    }
    blocks++;
    block = malloc((size_t)size);
    memset(block, 0x55, (size_t)size);
    return block;
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    blocks--;
    free(block);
}

void sprite_play_init(struct sprite_play *play)
{
    memset(play, 0, sizeof *play);
}

void sprite_play_seek(struct sprite_play *play, const struct sprite_frame *list,
                      Float age)
{
    CHECK_PTR(list, frames);
    play->age = age;
}

/* a play ends past an age of 10 */
int sprite_play_step(struct sprite_play *play, const struct sprite_frame *list)
{
    CHECK_PTR(list, frames);
    return ++play->age > 10.0F ? SPRITE_END : 0;
}

void sprite_render(NJS_POINT3 *pos, struct sprite_body *body,
                   struct sprite_play *play, const struct sprite_frame *list)
{
    CHECK_PTR(pos, &body->pos);
    CHECK_PTR(list, frames);
    CHECK(drawn < 8);
    drawn_x[drawn++] = pos->x;
}

static void add(Float x, Float age)
{
    NJS_POINT3 pos = {x, 0.0F, 0.0F};
    NJS_VECTOR speed = {0.0F, 4.0F, 0.0F};

    sprite_pool_add(&made, &pos, &speed, age, -2.0F);
}

static struct sprite_pool *setup(int count)
{
    blocks = 0;
    CHECK_PTR(sprite_pool_create(count, &motion, frames, NULL), &made);
    return made.extra;
}

static void step(void)
{
    drawn = 0;
    made.step(&made);
}

TEST(a_body)
{
    struct sprite_body body;
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {8.0F, 4.0F, -2.0F};

    memset(&body, 0xff, sizeof body);
    sprite_body_init(&body, NULL, NULL);
    CHECK_FLOAT(body.pos.x, 0.0F);
    CHECK_FLOAT(body.pos.y, 0.0F);
    CHECK_FLOAT(body.pos.z, 0.0F);
    CHECK_FLOAT(body.speed.x, 0.0F);
    CHECK_FLOAT(body.speed.y, 0.0F);
    CHECK_FLOAT(body.speed.z, 0.0F);
    CHECK_FLOAT(body.scale, 1.0F);
    CHECK_FLOAT(body.depth, 0.0F);
    sprite_body_init(&body, &pos, &speed);
    sprite_body_move(&body, &motion);
    CHECK_FLOAT(body.pos.x, 9.0F);
    CHECK_FLOAT(body.pos.y, 6.0F);
    CHECK_FLOAT(body.pos.z, 1.0F);
    CHECK_FLOAT(body.speed.x, 4.0F);
    CHECK_FLOAT(body.speed.y, 2.25F);
    CHECK_FLOAT(body.speed.z, -1.0F);
}

TEST(a_pool_fills_and_no_more)
{
    struct sprite_pool *pool = setup(2);

    CHECK_INT(pool->capacity, 2);
    step();
    CHECK_INT(drawn, 0);
    add(1.0F, 3.0F);
    add(2.0F, 0.0F);
    add(3.0F, 0.0F);
    CHECK_INT(pool->count, 2);
    CHECK_FLOAT(pool->slots[0].play.age, 3.0F);
    CHECK_FLOAT(pool->slots[0].body.depth, -2.0F);
    CHECK_FLOAT(pool->slots[0].body.scale, 1.0F);
    step();
    CHECK_INT(drawn, 2);
    CHECK_FLOAT(pool->slots[1].body.pos.y, 4.0F);
    CHECK_FLOAT(pool->slots[1].body.speed.y, 2.25F);
    drawn = 0;
    made.draw(&made);
    CHECK_INT(drawn, 2);
}

TEST(the_only_sprite_ends)
{
    struct sprite_pool *pool = setup(2);

    add(1.0F, 10.0F);
    CHECK_FLOAT(pool->slots[0].body.pos.x, 1.0F);
    step();
    CHECK_INT(pool->count, 0);
    CHECK_INT(drawn, 0);
}

TEST(an_ended_sprite_frees_its_slot)
{
    struct sprite_pool *pool = setup(4);

    add(1.0F, 10.0F);
    add(2.0F, 0.0F);
    add(3.0F, 10.0F);
    add(4.0F, 10.0F);
    step(); /* the last takes a freed one's place, and steps too */
    CHECK_INT(pool->count, 1);
    CHECK_INT(drawn, 1);
    CHECK_FLOAT(drawn_x[0], 2.0F);
    CHECK_FLOAT(pool->slots[1].play.age, 1.0F);
    add(5.0F, 0.0F);
    add(6.0F, 0.0F);
    add(7.0F, 0.0F);
    add(8.0F, 0.0F);
    CHECK_INT(pool->count, 4);
    step();
    CHECK_INT(drawn, 4);
    CHECK_FLOAT(drawn_x[0], 2.0F); /* which none of them took */
    CHECK_FLOAT(drawn_x[1] + drawn_x[2] + drawn_x[3], 18.0F);
    pool->count = 0;
    sprite_pool_remove(&made, 0); /* an empty pool stays so */
    CHECK_INT(pool->count, 0);
}

static Bool own_step(struct sprite_slot *slot, struct sprite_motion *with,
                     const struct sprite_frame *list)
{
    CHECK_PTR(list, frames);
    CHECK_FLOAT(with->drag, 0.5F);
    return ++ended != 2;
}

TEST(a_step_of_its_own)
{
    struct sprite_pool *pool;

    sprite_pool_create(3, &motion, frames, own_step);
    pool = made.extra;
    add(1.0F, 99.0F);
    add(2.0F, 99.0F);
    add(3.0F, 99.0F);
    step();
    CHECK_INT(ended, 3);
    CHECK_INT(pool->count, 2);
    CHECK_FLOAT(drawn_x[0], 1.0F);
    CHECK_FLOAT(drawn_x[1], 3.0F);
    CHECK_FLOAT(pool->slots[0].body.pos.y, 0.0F);
}

TEST(its_end_frees_its_arrays)
{
    setup(2);
    CHECK_INT(blocks, 4);
    made.destructor(&made);
    CHECK_INT(blocks, 1); /* the pool, which the task's end frees */
}

TEST(no_task_or_no_memory)
{
    no_task = TRUE;
    CHECK_PTR(sprite_pool_create(2, &motion, frames, NULL), NULL);
    CHECK_INT(destroys, 0);
    no_task = FALSE;
    fail_at = 1;
    CHECK_PTR(sprite_pool_create(2, &motion, frames, NULL), NULL);
    CHECK_INT(destroys, 1);
}
