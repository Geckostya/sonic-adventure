/* modules/b_e101_r/effects.c: the lightning, puffs, sparks and flames E-101
 * mkII gives off */
#include "check.h"

#include <ninja.h>
#include <sg_xpt.h>

#include "b_e101_r/effects.h"
#include "b_e101_r/files.h"
#include "effect/sprite.h"

/* a texture's record fits its name's pointer, and not a console's word */
#define texaddr filename
#include "b_e101_r/effects.c"
#undef texaddr

#include "system/frame.h"

#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static NJS_TEXMEMLIST memory[4];
static NJS_TEXNAME names[4];
static NJS_TEXLIST textures = {names, 4};
static struct task pools[2];
static Bool (*pool_step)(struct sprite_slot *slot, struct sprite_motion *motion,
                         const struct sprite_frame *frames);
static NJS_POINT3 bolt_at, dust_at, bomb_at, beam_from, spark_at, flash_at,
    glow_at[2], line_from[2], line_to[2];
static NJS_VECTOR dust_speed, spark_speed;
static Float bomb_scale, beam_length, spark_age, spark_depth, glow_scale,
    line_width;
static Uint32 line_texture;
static int bolts, dusts, bombs, beams, sparks, flashes, glows, lines, plays,
    destroyed, bound, spark_pool;
static int play_result;

/* ---- the fakes ---------------------------------------------------------- */

void task_destroy(struct task *task)
{
    CHECK(task != NULL);
    destroyed++;
}

void lightning_create(NJS_POINT3 *pos, Float size)
{
    CHECK_FLOAT(size, 1.0F);
    bolt_at = *pos;
    bolts++;
}

void dust_create_glow(struct dust_params *params)
{
    dust_at = params->pos;
    dust_speed = params->speed;
    dusts++;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    bomb_at = *pos;
    bomb_scale = scale;
    bombs++;
}

void beam_create(NJS_POINT3 *pos, struct beam_params *params)
{
    beam_from = *pos;
    beam_length = params->length;
    CHECK_INT(params->max_speed, 54);
    beams++;
}

void sprite_bind(NJS_TEXLIST *list, const struct sprite_frame *frames,
                 int flags)
{
    CHECK_PTR(list, &textures);
    CHECK(frames != NULL);
    CHECK_INT(flags, 0);
    bound++;
}

struct task *sprite_pool_create(int count, struct sprite_motion *motion,
                                const struct sprite_frame *frames,
                                Bool (*step)(struct sprite_slot *slot,
                                             struct sprite_motion *motion,
                                             const struct sprite_frame *frames))
{
    CHECK_FLOAT(motion->drag, 0.03F);
    CHECK_FLOAT(motion->gravity, 0.0F);
    if (count == 100) {
        CHECK_PTR(frames, beam_spark_frames);
        pool_step = step;
        return &pools[0];
    }
    CHECK_INT(count, 20);
    CHECK_PTR(frames, swat_spark_frames);
    CHECK(step == NULL);
    return &pools[1];
}

void sprite_pool_add(struct task *task, NJS_POINT3 *pos, NJS_VECTOR *speed,
                     Float age, Float depth)
{
    spark_pool = (int)(task - pools);
    spark_at = *pos;
    spark_speed = *speed;
    spark_age = age;
    spark_depth = depth;
    sparks++;
}

int sprite_play_step(struct sprite_play *play,
                     const struct sprite_frame *frames)
{
    CHECK(play != NULL);
    CHECK_PTR(frames, beam_spark_frames);
    return play_result;
}

struct task *sprite_create(NJS_POINT3 *pos, struct sprite_desc *desc, int flags)
{
    CHECK_INT(flags, SPRITE_MOVES);
    CHECK_PTR(desc->frames, swat_flash_frames);
    CHECK_FLOAT(desc->scale, 1.0F);
    CHECK_FLOAT(desc->depth, -15.0F);
    CHECK_FLOAT(desc->rate, 1.0F);
    flash_at = *pos;
    flashes++;
    return NULL;
}

void sprite_set(struct sprite *sprite, NJS_POINT3 *pos,
                struct sprite_desc *desc, int flags)
{
    CHECK(sprite != NULL);
    CHECK(pos != NULL);
    CHECK_INT(flags, SPRITE_MOVES);
    CHECK_PTR(desc->frames, jet_glow_frames);
    CHECK_FLOAT(desc->depth, -3.0F);
}

int sprite_step(struct sprite *sprite)
{
    CHECK(sprite != NULL);
    plays++;
    return 0;
}

void sprite_draw_at(struct sprite *sprite, NJS_POINT3 *pos)
{
    glow_scale = sprite->body.scale;
    glow_at[glows++ & 1] = *pos;
}

void beam_draw_line_textured(NJS_POINT3 *from, NJS_POINT3 *to, Float *width,
                             struct beam_texture *texture)
{
    CHECK_FLOAT(width[0], width[1]);
    line_width = width[0];
    line_texture = texture->texture;
    line_from[lines & 1] = *from;
    line_to[lines++ & 1] = *to;
}

static void begin(void)
{
    int i;

    children_begin();
    roll_all(0.5F);
    for (i = 0; i < 4; i++) {
        names[i].filename = &memory[i];
        memory[i].globalIndex = 100 + (Uint32)i;
        jet_frames[i].texture = 3 - (Uint32)i;
    }
    e101_r_texlist = &textures;
    jets_task = beam_spark_pool = swat_spark_pool = NULL;
    frame_step = 0;
    bolts = dusts = bombs = beams = sparks = flashes = glows = lines = 0;
    plays = destroyed = bound = play_result = 0;
}

/* ---- the shared effects ------------------------------------------------- */

TEST(lightning_flashes_about_a_point_for_a_second)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    int i;

    begin();
    e101_mk2_lightning_create(&pos);
    for (i = 1; i < 60; i++) {
        STEP_CHILD(0);
        CHECK_INT(bolts, i);
        CHECK_INT(killed, 0);
    }
    CHECK_AT(bolt_at, 10.0F, 20.0F, 30.0F);
    STEP_CHILD(0);
    CHECK_INT(bolts, 59);
    CHECK_INT(killed, 1);
    begin();
    e101_mk2_lightning_create(&pos);
    pos.x = 0.0F; /* it follows */
    roll_all(0.0F);
    STEP_CHILD(0);
    CHECK_AT(bolt_at, -9.0F, 11.0F, 21.0F);
    frame_step = 1;
    STEP_CHILD(0);
    CHECK_INT(bolts, 1);
    no_tasks = TRUE;
    e101_mk2_lightning_create(&pos);
    CHECK_INT(made, 1);
}

TEST(some_burst_within_a_range)
{
    static const struct {
        Float share, offset, scale;
    } cases[] = {{0.0F, -4.0F, 0.3F}, {0.5F, 0.0F, 0.5F}, {0.75F, 2.0F, 0.6F}};
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    int i;

    begin();
    for (i = 0; i < 3; i++) {
        roll_all(cases[i].share);
        e101_mk2_lightning_near(&pos, 4.0F);
        CHECK_AT(bolt_at, 10.0F + cases[i].offset, 20.0F + cases[i].offset,
                 30.0F + cases[i].offset);
        e101_mk2_bomb_near(&pos, 4.0F);
        CHECK_AT(bomb_at, 10.0F + cases[i].offset, 20.0F + cases[i].offset,
                 30.0F + cases[i].offset);
        CHECK_NEAR(bomb_scale, cases[i].scale, 1e-4F);
    }
    CHECK_INT(bolts, 3);
    CHECK_INT(bombs, 3);
}

TEST(thrust_puffs_scatter_but_at_one_height)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    NJS_VECTOR dir = {1.0F, 2.0F, 3.0F};

    begin();
    e101_mk2_thrust_puff(&pos, &dir);
    CHECK_AT(dust_at, 10.0F, 20.0F, 30.0F);
    CHECK_AT(dust_speed, 1.0F, 2.0F, 3.0F);
    roll_all(0.0F);
    e101_mk2_thrust_puff(&pos, &dir);
    CHECK_AT(dust_at, 9.0F, 20.0F, 29.0F);
    CHECK_AT(dust_speed, 0.0F, 1.0F, 2.0F);
    CHECK_INT(dusts, 2);
}

TEST(a_light_burst_is_a_beam)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};

    begin();
    e101_mk2_light_burst(&pos, 45.0F);
    CHECK_INT(beams, 1);
    CHECK_FLOAT(beam_length, 45.0F);
    CHECK_AT(beam_from, 10.0F, 20.0F, 30.0F);
}

/* ---- the sparks --------------------------------------------------------- */

TEST(beam_sparks_close_on_their_point)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    struct sprite_slot slot;
    struct sprite_motion motion;

    begin();
    e101_mk2_beam_sparks_init();
    CHECK_INT(bound, 1);
    roll_all(0.75F);
    e101_mk2_beam_sparks(&pos);
    CHECK_INT(sparks, 3);
    CHECK_INT(spark_pool, 0);
    CHECK_AT(spark_at, 0.0F, 10.0F, 20.0F);
    CHECK_AT(spark_speed, 0.1F, 0.1F, 0.1F);
    CHECK_FLOAT(spark_age, 0.0F);
    CHECK_FLOAT(spark_depth, 0.0F);
    memset(&slot, 0, sizeof slot);
    slot.body.pos = spark_at;
    CHECK_INT(pool_step(&slot, &motion, beam_spark_frames), TRUE);
    CHECK_AT(slot.body.pos, 0.3F, 10.3F, 20.3F);
    play_result = SPRITE_END;
    CHECK_INT(pool_step(&slot, &motion, beam_spark_frames), FALSE);
    CHECK_AT(slot.body.pos, 0.591F, 10.591F, 20.591F);
}

TEST(a_swat_flashes_and_throws_fifteen_sparks)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};

    begin();
    e101_mk2_swat_sparks_init();
    CHECK_INT(bound, 2);
    roll_all(0.75F);
    e101_mk2_swat_sparks(&pos);
    CHECK_INT(flashes, 1);
    CHECK_AT(flash_at, 10.0F, 20.0F, 30.0F);
    CHECK_INT(sparks, 15);
    CHECK_INT(spark_pool, 1);
    CHECK_AT(spark_at, 10.0F, 20.0F, 30.0F);
    CHECK_AT(spark_speed, 1.0F, 1.0F, 1.0F);
    CHECK_FLOAT(spark_age, 11.25F);
    CHECK_FLOAT(spark_depth, -15.0F);
}

TEST(pools_end_if_there_are_any)
{
    begin();
    e101_mk2_beam_sparks_clear();
    e101_mk2_swat_sparks_clear();
    CHECK_INT(killed, 0);
    beam_spark_pool = task_create(TASK_WORK, 1, task_destroy);
    e101_mk2_beam_sparks_clear();
    CHECK_INT(killed, 1);
    swat_spark_pool = task_create(TASK_WORK, 1, task_destroy);
    e101_mk2_swat_sparks_clear();
    CHECK_INT(killed, 2);
}

/* ---- the jets ----------------------------------------------------------- */

static NJS_POINT3 mouths[2];
static NJS_VECTOR ways[2];

#define JETS ((struct jets *)children[0].task.extra)

static void begin_jets(void)
{
    begin();
    mouths[0].x = 1.0F;
    mouths[1].x = -1.0F;
    ways[0].y = -2.0F;
    ways[1].z = 3.0F;
    e101_mk2_jets_create(mouths, ways);
}

static void step(int count)
{
    while (count-- > 0) {
        glows = lines = 0;
        STEP_CHILD(0);
    }
}

TEST(jets_glow_even_with_no_flame)
{
    begin_jets();
    step(1);
    CHECK_INT(glows, 2);
    CHECK_INT(lines, 0);
    CHECK_FLOAT(glow_scale, 1.0F);
    CHECK_FLOAT(glow_at[0].x, 1.0F);
    CHECK_FLOAT(glow_at[1].x, -1.0F);
    CHECK_INT(plays, 1);
}

TEST(a_flare_grows_the_flames)
{
    begin_jets();
    e101_mk2_jets_set_state(JETS_FLARE);
    step(1);
    CHECK_INT(JETS->state, JETS_FLARING);
    CHECK_FLOAT(JETS->glow_scale, 5.0F);
    step(1);
    CHECK_INT(lines, 2);
    CHECK_FLOAT(line_width, 0.25F);
    CHECK_FLOAT(glow_scale, 5.0F);
    CHECK_AT(line_from[0], 1.0F, 0.0F, 0.0F);
    CHECK_AT(line_to[0], 1.0F, -2.0F, 0.0F);
    CHECK_AT(line_from[1], -1.0F, 0.0F, 0.0F);
    CHECK_AT(line_to[1], -1.0F, 0.0F, 3.0F);
    step(1);
    CHECK_FLOAT(line_width, 0.375F);
    CHECK_FLOAT(glow_scale, 4.0F);
    CHECK_AT(line_to[0], 1.0F, -3.0F, 0.0F);
    step(20);
    CHECK_FLOAT(JETS->scale, 30.0F);
    CHECK_FLOAT(JETS->glow_scale, 1.0F);
}

TEST(settled_flames_die_down)
{
    begin_jets();
    e101_mk2_jets_set_state(JETS_FLARE);
    step(1);
    e101_mk2_jets_set_state(JETS_SETTLE);
    step(1);
    CHECK_INT(JETS->state, JETS_DYING);
    CHECK_FLOAT(JETS->scale, 1.0F);
    CHECK_FLOAT(JETS->glow_scale, 5.0F);
    step(1);
    CHECK_FLOAT(JETS->glow_scale, 1.0F);
    CHECK_FLOAT(JETS->scale, 0.8F);
    step(7); /* the last draws at 0.8 to the 7th, 0.2097 */
    CHECK_INT(lines, 2);
    step(1);
    CHECK_INT(lines, 0);
    CHECK_INT(glows, 2);
}

TEST(flames_turn_through_four_textures)
{
    int i;

    begin_jets();
    JETS->state = JETS_FLARING;
    JETS->scale = 1.0F;
    for (i = 0; i < 10; i++) {
        step(1);
        CHECK_INT((int)line_texture, 103 - (i % 4)); /* its table runs back */
    }
}

TEST(there_is_one_pair_of_jets)
{
    begin_jets();
    e101_mk2_jets_create(mouths, ways);
    CHECK_INT(made, 1);
    e101_mk2_jets_destroy();
    CHECK_INT(killed, 1);
    e101_mk2_jets_destroy();
    CHECK_INT(killed, 1);
    e101_mk2_jets_set_state(JETS_FLARE); /* to none */
    CHECK_INT(JETS->state, JETS_DYING);
    no_memory = TRUE;
    e101_mk2_jets_create(mouths, ways);
    CHECK_INT(destroyed, 1);
    CHECK_PTR(jets_task, NULL);
    no_tasks = TRUE;
    e101_mk2_jets_create(mouths, ways);
    CHECK_INT(destroyed, 1);
    CHECK_PTR(jets_task, NULL);
}
