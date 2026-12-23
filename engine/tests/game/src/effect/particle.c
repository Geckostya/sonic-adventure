/* src/effect/particle.c: particles from a free list, in pools */
#include "check.h"

#include <stdlib.h>

#include "effect/particle.c"

#define COUNT 4

static struct particle buffer[COUNT];
static NJS_TEXLIST texlist;
static NJS_TEXANIM frames[2];
static struct particle_anim anim = {&texlist, frames, 2, 5, 6};
static int blocks;
static Bool heap_full;
static int steps, pool_steps, fog, prints;
static struct {
    NJS_SPRITE sprite;
    NJS_ARGB color;
    Float depth;
    Int frame;
    Int src;
    Int dst;
} drawn[COUNT];
static int draws;
static NJS_ARGB material;
static Float depth;
static Int blend[2];

void *heap_calloc(int count, int size)
{
    if (heap_full) {
        return NULL;
    }
    blocks++;
    return calloc((size_t)count, (size_t)size);
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    blocks--;
    free(block);
}

void njFogDisable(void)
{
    fog--;
}

void njFogEnable(void)
{
    fog++;
}

void njSetConstantMaterial(NJS_ARGB *color)
{
    material = *color;
}

void njColorBlendingMode(Int target, Int mode)
{
    blend[target == NJD_DESTINATION_COLOR] = mode;
}

void sprite_set_depth(Float to)
{
    depth = to;
}

void sprite_draw_3d(NJS_SPRITE *sprite, Int frame, Uint32 attr)
{
    CHECK(draws < COUNT);
    CHECK_INT(attr, NJD_SPRITE_ANGLE | NJD_SPRITE_COLOR | NJD_SPRITE_SCALE |
                        NJD_SPRITE_ALPHA);
    drawn[draws].sprite = *sprite;
    drawn[draws].color = material;
    drawn[draws].depth = depth;
    drawn[draws].src = blend[0];
    drawn[draws].dst = blend[1];
    drawn[draws++].frame = frame;
}

static char printed[256];

void njPrintC(Int loc, const char *text)
{
    snprintf(printed + strlen(printed), sizeof printed - strlen(printed),
             "%d,%d %s;", (int)(loc >> 16), (int)(loc & 0xffff), text);
}

void njPrintD(Int loc, Int value, Int digits)
{
    snprintf(printed + strlen(printed), sizeof printed - strlen(printed),
             "%d,%d %d.%d;", (int)(loc >> 16), (int)(loc & 0xffff), (int)value,
             (int)digits);
    prints++;
}

static int laps;

Float timer_lap(void)
{
    return laps++ == 0 ? 7.9F : 8.9F;
}

static void step(struct particle *particle, struct particle_pool *pool)
{
    steps++;
}

static void step_once(struct particle *particle, struct particle_pool *pool)
{
    steps++;
    particle_kill(particle);
}

static void pool_step(struct particle_pool *pool)
{
    pool_steps++;
}

static struct particle_pool *setup(void)
{
    memset(buffer, 0, sizeof buffer);
    blocks = steps = pool_steps = draws = fog = prints = 0;
    heap_full = FALSE;
    frame_step = 0;
    debug_page = 0;
    particle_init(buffer, COUNT);
    return particle_pool_create(&anim, 0);
}

static int count_free(void)
{
    struct particle *particle;
    int count = 0;

    for (particle = particle_free_list; particle != NULL;
         particle = particle->next) {
        CHECK(++count <= COUNT);
    }
    CHECK_INT(count, particle_free_count);
    return count;
}

TEST(alloc_until_none_is_left)
{
    struct particle_pool *pool = setup();
    int i;

    for (i = 0; i < COUNT; i++) {
        CHECK_PTR(particle_alloc(pool, step), &buffer[i]);
        CHECK_PTR(pool->particles, &buffer[i]);
        CHECK_FLOAT(buffer[i].depth, 0.0F);
        CHECK_INT(count_free(), COUNT - 1 - i);
    }
    CHECK_PTR(particle_alloc(pool, step), NULL);
    CHECK_INT(pool->count, COUNT);
    CHECK_PTR(particle_alloc(NULL, step), NULL);
    particle_run();
    CHECK_INT(steps, COUNT);
}

TEST(a_pool_of_one_and_a_set_depth)
{
    struct particle_pool *pool;

    setup();
    particle_init(buffer, 1);
    particle_set_depth(-3.0F);
    pool = particle_pool_create(&anim, 0);
    CHECK_FLOAT(particle_alloc(pool, step)->depth, -3.0F);
    CHECK_PTR(particle_alloc(pool, step), NULL);
}

TEST(ended_particles_go_back)
{
    struct particle_pool *pool = setup();
    struct particle *middle;

    particle_alloc(pool, step);
    middle = particle_alloc(pool, step);
    particle_alloc(pool, step);
    particle_kill(middle);
    particle_run();
    CHECK_INT(steps, 2);
    CHECK_INT(pool->count, 2);
    CHECK_INT(count_free(), 2);
    CHECK_PTR(pool->particles, &buffer[2]);
    CHECK_PTR(buffer[2].next, &buffer[0]);
    particle_kill(&buffer[2]); /* the first */
    particle_run();
    CHECK_PTR(pool->particles, &buffer[0]);
    particle_kill(&buffer[0]); /* the last */
    particle_run();
    CHECK_PTR(pool->particles, NULL);
    CHECK_INT(pool->count, 0);
    CHECK_INT(count_free(), COUNT);
    /* one that ends in its step goes back at the next run */
    particle_alloc(pool, step_once);
    particle_run();
    CHECK_INT(pool->count, 1);
    particle_run();
    CHECK_INT(pool->count, 0);
}

TEST(a_dead_pool_goes_once_it_is_empty)
{
    struct particle_pool *first = setup();
    struct particle_pool *second = particle_pool_create(&anim, 8);
    struct particle_pool *third = particle_pool_create(&anim, 0);

    CHECK_PTR(first->work, NULL);
    third->flags = POOL_DEAD;
    particle_run();
    third = particle_pool_create(&anim, 1);
    CHECK_PTR(third->work, third + 1);
    CHECK_PTR(second->work, second + 1);
    CHECK_INT(((Sint32 *)second->work)[1], 0);
    CHECK_INT(particle_pool_count, 3);
    particle_alloc(second, step_once);
    particle_pool_kill(second);
    particle_run();
    CHECK_INT(steps, 1); /* its particles still run */
    particle_run();
    CHECK_INT(particle_pool_count, 3);
    particle_run();
    CHECK_INT(particle_pool_count, 2);
    CHECK_PTR(particle_pools, third);
    CHECK_PTR(third->next, first);
    particle_pool_kill(third); /* the first in the list */
    particle_run();
    CHECK_PTR(particle_pools, first);
    CHECK_PTR(first->next, NULL);
    CHECK_INT(blocks, 1);
}

TEST(two_dead_pools_in_a_row)
{
    struct particle_pool *first = setup();
    struct particle_pool *second = particle_pool_create(&anim, 0);
    struct particle_pool *third = particle_pool_create(&anim, 0);

    particle_alloc(third, step);
    particle_pool_kill(third); /* dead, but holding one */
    particle_pool_kill(second);
    particle_pool_kill(first);
    particle_run();
    CHECK_INT(blocks, 1);
    CHECK_PTR(particle_pools, third);
    CHECK_PTR(third->next, NULL);
}

TEST(a_release_returns_the_particles_now)
{
    struct particle_pool *pool = setup();

    particle_pool_release(pool); /* with none */
    pool = setup();
    particle_alloc(pool, step);
    particle_alloc(pool, step);
    particle_pool_release(pool);
    CHECK_PTR(pool->particles, NULL);
    CHECK_INT(pool->count, 0);
    CHECK_INT(count_free(), COUNT);
    particle_alloc(pool, step);
    particle_pool_release(pool); /* already dead: it stays as it is */
    CHECK_INT(pool->count, 1);
    particle_run();
    CHECK_INT(blocks, 1); /* for the one it holds */
}

TEST(release_all_empties_every_pool)
{
    struct particle_pool *first = setup();
    struct particle_pool *second = particle_pool_create(&anim, 0);

    particle_pool_create(&anim, 0); /* an empty one */
    particle_alloc(first, step);
    particle_alloc(first, step);
    particle_alloc(second, step);
    particle_release_all();
    CHECK_INT(count_free(), COUNT);
    CHECK_INT(first->count, 0);
    CHECK_PTR(second->particles, NULL);
    CHECK_INT(first->flags, 0);
    particle_run();
    CHECK_INT(steps, 0);
}

TEST(free_all_frees_the_pools)
{
    struct particle_pool *pool = setup();

    particle_pool_create(&anim, 0);
    particle_alloc(pool, step);
    particle_free_all();
    CHECK_INT(blocks, 0);
    CHECK_PTR(particle_pools, NULL);
    CHECK_INT(particle_pool_count, 0);
    CHECK_INT(count_free(), COUNT);
}

TEST(a_pool_steps_unless_paused_or_dead)
{
    struct particle_pool *pool = setup();

    CHECK_INT(particle_pool_step(pool), TRUE); /* with no step */
    pool->step = pool_step;
    CHECK_INT(particle_pool_step(pool), TRUE);
    CHECK_INT(pool_steps, 1);
    particle_pool_pause(pool);
    CHECK_INT(particle_pool_step(pool), FALSE);
    particle_pool_resume(pool);
    CHECK_INT(particle_pool_step(pool), TRUE);
    particle_pool_pause(pool);
    particle_pool_kill(pool);
    particle_pool_resume(pool); /* does nothing to a dead one */
    CHECK_INT(pool->flags, POOL_PAUSED | POOL_DEAD);
    CHECK_INT(particle_pool_step(pool), FALSE);
    pool->flags = POOL_DEAD;
    CHECK_INT(particle_pool_step(pool), FALSE);
    CHECK_INT(pool_steps, 2);
}

TEST(no_pool_without_an_animation_or_memory)
{
    setup();
    CHECK_PTR(particle_pool_create(NULL, 0), NULL);
    heap_full = TRUE;
    CHECK_PTR(particle_pool_create(&anim, 0), NULL);
    CHECK_INT(particle_pool_count, 1);
}

TEST(drawing)
{
    struct particle_pool *pool = setup();
    struct particle *particle = particle_alloc(pool, step);

    particle->pos.y = 7.0F;
    particle->scale = 3.0F;
    particle->ang = 0x123;
    particle->frame = 1;
    particle->color.r = 0.5F;
    particle->depth = -9.0F;
    particle_kill(particle_alloc(pool, step));
    debug_page = 1;
    laps = 0;
    printed[0] = 0;
    particle_run();
    CHECK_STR(printed, "30,10 SPR TASK;30,11 MAX:;35,11 4.4;"
                       "30,12 NUM:;35,12 1.4;30,13 EXEC:;35,13 7.4;"
                       "30,14 DRAW:;35,14 8.4;");
    CHECK_INT(draws, 1);
    CHECK_INT(prints, 4);
    CHECK_FLOAT(drawn[0].sprite.p.y, 7.0F);
    CHECK_FLOAT(drawn[0].sprite.sx, 3.0F);
    CHECK_FLOAT(drawn[0].sprite.sy, 3.0F);
    CHECK_INT(drawn[0].sprite.ang, 0x123);
    CHECK_PTR(drawn[0].sprite.tlist, &texlist);
    CHECK_PTR(drawn[0].sprite.tanim, frames);
    CHECK_FLOAT(drawn[0].color.r, 0.5F);
    CHECK_FLOAT(drawn[0].depth, -9.0F);
    CHECK_INT(drawn[0].frame, 1);
    CHECK_INT(drawn[0].src, 5);
    CHECK_INT(drawn[0].dst, 6);
    CHECK_FLOAT(material.r, 0.0F);
    CHECK_INT(fog, 0);
    CHECK_INT(particle_drawn, 1);
    debug_page = 0;
    frame_step = 1;
    particle_run();
    CHECK_INT(draws, 1);
    CHECK_INT(steps, 2);
    CHECK_INT(prints, 4);
}
