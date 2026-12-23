/* src/effect/sparkle.c: glints that drift, and a glint that comes and goes */
#include <stdlib.h>

/* rand gives what the test sets */
static int next_random;

static int test_rand(void)
{
    return next_random;
}

#include "check.h"

#define rand test_rand
#include "effect/sparkle.c"
#undef rand

static struct task made;
static struct task_work made_work;
static struct particle particle;
static struct particle_pool pool;
static int kills, draws;
static Int drawn;
static NJS_SPRITE drawn_sprite;
static Bool pool_full;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 3);
    memset(&made, 0, sizeof made);
    memset(&made_work, 0, sizeof made_work);
    made.work = &made_work;
    made.step = step;
    return &made;
}

void task_kill(struct task *task)
{
    kills++;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int texture, Uint32 attr)
{
    CHECK_INT(attr, NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA);
    drawn_sprite = *sprite;
    drawn = texture;
    draws++;
}

struct particle *particle_alloc(struct particle_pool *from,
                                void (*step)(struct particle *particle,
                                             struct particle_pool *pool))
{
    CHECK_PTR(from, &pool);
    particle.step = step;
    return pool_full ? NULL : &particle;
}

void particle_kill(struct particle *dead)
{
    CHECK_PTR(dead, &particle);
    kills++;
}

TEST(a_glint_plays_its_frames_and_ends)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    int i;

    sparkle_create_glint(&pos, 5.0F, 0.5F);
    CHECK_FLOAT(made_work.scl.x, 0.5F);
    for (i = 1; i < GLINT_FRAMES * 2; i++) {
        made.step(&made);
        CHECK_INT(draws, i);
        CHECK_FLOAT(made_work.scl.z, (Float)i * 0.5F);
    }
    CHECK_FLOAT(drawn_sprite.p.y, 2.0F);
    CHECK_FLOAT(drawn_sprite.sx, 0.5F);
    CHECK_FLOAT(drawn_sprite.sy, 0.5F);
    CHECK_INT(drawn_sprite.ang, 0);
    CHECK_PTR(drawn_sprite.tlist, &sparkle_texlist);
    CHECK_INT(kills, 0);
    made.step(&made);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, i - 1);
    /* the game's bug: its frame is now one past the table, and its draw,
     * which the pause menu runs, would read glint_textures there */
    CHECK_FLOAT(made_work.scl.z, (Float)GLINT_FRAMES);
    CHECK_PTR(made.draw, glint_draw);
}

TEST(a_sparkle_drifts_and_shrinks)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {1.0F, 1.0F, -1.0F};
    Float scale;
    Angle ang;
    int i;

    pool.anim = &sparkle_anim;
    sparkle_pool.pool = &pool;
    sparkle_create(&pos, &speed, 2.0F, 0x100);
    CHECK_FLOAT(particle.color.a, 1.0F);
    CHECK(SPARKLE(&particle)->spin >= -0x80);
    CHECK(SPARKLE(&particle)->spin <= 0x80);
    scale = particle.scale;
    CHECK_FLOAT(scale, 2.0F * SPARKLE_SIZE);
    ang = particle.ang;
    particle.step(&particle, &pool);
    CHECK_FLOAT(particle.pos.x, 1.0F + 1.02F);
    CHECK_FLOAT(particle.pos.y, 2.0F + 0.98F);
    CHECK_FLOAT(particle.pos.z, 3.0F - 1.02F);
    CHECK_INT(particle.ang, ang + SPARKLE(&particle)->spin);
    CHECK_NEAR(particle.scale, scale * 59.0F / 60.0F, 0.0001F);
    CHECK_INT(particle.frame, 0);
    for (i = 0; kills == 0 && i < 10000; i++) {
        particle.step(&particle, &pool);
        CHECK(particle.frame >= 0 && particle.frame < SPARKLE_FRAMES);
    }
    CHECK_INT(particle.frame, SPARKLE_FRAMES - 1);
    CHECK_NEAR((Float)i, (Float)(SPARKLE_FRAMES * 100), 2.0F);
}

TEST(a_sparkles_turn_and_spin_are_random)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

    pool.anim = &sparkle_anim;
    sparkle_pool.pool = &pool;
    next_random = 0;
    sparkle_create(&pos, &pos, 1.0F, 0x1000);
    CHECK_INT(particle.ang, 0);
    CHECK_INT(SPARKLE(&particle)->spin, -0x800);
    next_random = (int)(0.25F / RAND_SCALE); /* a quarter of the way */
    sparkle_create(&pos, &pos, 1.0F, 0x1000);
    CHECK_NEAR((Float)particle.ang, 16384.0F, 4.0F);
    CHECK_INT(SPARKLE(&particle)->spin, 0x400 - 0x800);
    CHECK_FLOAT(particle.scale, SPARKLE_SIZE);
    sparkle_create(&pos, &pos, 0.5F, 0x1000);
    CHECK_FLOAT(particle.scale, 0.5F * SPARKLE_SIZE);
}

TEST(a_full_pool_makes_no_sparkle)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

    sparkle_pool.pool = &pool;
    pool_full = TRUE;
    sparkle_create(&pos, &pos, 1.0F, 0);
    CHECK_FLOAT(particle.pos.x, 0.0F);
}
