/* modules/b_robo/effects.c: the lights and the smoke of ZERO's fight: his
 * glow, the sparkles, the zaps, the chains of light, and what each random
 * effect scatters */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <string.h>

#include "enemy/enemy.h"

/* the texture's record lies past a 32-bit address here, so the name's
 * pointer holds it */
#define texaddr filename
#include "b_robo/effects.c"
#undef texaddr

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#define GLOW (&room[0].glow)

static union {
    void *pointer;
    Uint8 bytes[0x1000];
} models;
Uint8 *erobo_models = models.bytes;
static NJS_MODEL glow_model;
static NJS_MATERIAL glow_paint;
static NJS_TEXMEMLIST records_of[8];
static NJS_TEXNAME names[8];
static NJS_TEXLIST textures = {names, 8};
NJS_TEXLIST *erobo_textures = &textures;
static union {
    void *pointer;
    struct glow glow;
    struct zap zap;
    struct sparkles sparkles;
} room[4];
static NJS_MATRIX stack[16];
static NJS_POINT3 at;
static int allocated, glows, lines, sprites, bound, sets, beamed, dusts;
static Float seen_alpha, seen_length, seen_scale;
static NJS_POINT3 line_from[8], line_to[8], sprite_at[2], effect_at;
static Float line_width[2];
static Uint32 line_texture;
static struct beam_texture *line_quad;
static struct blast_params blown;
static struct dust_params dusted;
static struct sprite_desc described;
static int set_flags;

/* ---- the fakes ---------------------------------------------------------- */

void *heap_alloc(int size)
{
    CHECK(size <= (int)sizeof room[0]);
    CHECK(allocated < 4);
    memset(&room[allocated], 0xcd, sizeof room[0]);
    return &room[allocated++];
}

void erobo_explosion_create(struct blast_params *params)
{
    blown = *params;
}

void beam_create(NJS_POINT3 *pos, struct beam_params *params)
{
    CHECK_PTR(pos, &at);
    CHECK_INT(params->max_speed, 0x77);
    seen_length = params->length;
    beamed++;
}

void dust_create_from(struct dust_params *params)
{
    dusted = *params;
    dusts++;
}

void lightning_create(NJS_POINT3 *pos, Float size)
{
    CHECK_FLOAT(size, 1.0F);
    effect_at = *pos;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    effect_at = *pos;
    seen_scale = scale;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red + green + blue, 3.0F);
    seen_alpha = alpha;
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 middle = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(object, models.bytes + GLOW_OBJECT);
    njCalcPoint(NULL, &middle, &effect_at);
    glows++;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &textures);
    return 0;
}

void njColorBlendingMode(Int target, Int mode)
{
    (void)target;
    (void)mode;
}

void beam_draw_line_textured(NJS_POINT3 *from, NJS_POINT3 *to, Float *width,
                             struct beam_texture *texture)
{
    CHECK(lines < 8);
    line_from[lines] = *from;
    line_to[lines++] = *to;
    line_width[0] = width[0];
    line_width[1] = width[1];
    line_quad = texture;
    line_texture = texture->texture;
}

void sprite_bind(NJS_TEXLIST *texlist, const struct sprite_frame *frames,
                 int flags)
{
    CHECK_PTR(texlist, &textures);
    CHECK(frames == sparkles_frames || frames == spark_frames);
    CHECK_INT(flags, 0);
    bound++;
}

void sprite_set(struct sprite *sprite, NJS_POINT3 *pos,
                struct sprite_desc *desc, int flags)
{
    CHECK(sprite != NULL);
    CHECK(pos != NULL);
    described = *desc;
    set_flags = flags;
    sets++;
}

int sprite_step(struct sprite *sprite)
{
    CHECK(sprite != NULL);
    return 0;
}

void sprite_draw_at(struct sprite *sprite, NJS_POINT3 *pos)
{
    seen_scale = sprite->body.scale;
    sprite_at[sprites++ % 2] = *pos;
}

/* ---- the setting -------------------------------------------------------- */

static void begin(void)
{
    int i;

    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    glow_model.mats = &glow_paint;
    ((NJS_OBJECT *)(models.bytes + GLOW_OBJECT))->model = &glow_model;
    for (i = 0; i < 8; i++) {
        records_of[i].globalIndex = 100 + (Uint32)i;
        names[i].filename = &records_of[i];
        zap_frames[i].texture = 7 - (Uint32)i;
    }
    for (i = 0; i < CHAIN_TEXTURES; i++) {
        chain_frames[i].texture = (Uint32)i;
    }
    glow_task = sparkles_task = NULL;
    allocated = glows = lines = sprites = bound = sets = beamed = dusts = 0;
    frame_step = 0;
    at.x = 10.0F;
    at.y = 20.0F;
    at.z = 30.0F;
    roll_all(0.5F);
}

/* the glow is child 0, the sparkles child 1 */
static void begin_effects(void)
{
    begin();
    boss_body.pos = at;
    erobo_effects_start(&boss);
}

/* ---- the start and the end ---------------------------------------------- */

TEST(they_start_once_and_end)
{
    begin_effects();
    CHECK_INT(made, 2);
    CHECK_PTR(glow_task, &children[0].task);
    CHECK_PTR(sparkles_task, &children[1].task);
    CHECK_INT(bound, 2);
    CHECK_INT((int)zap_frames[0].index, 107);
    CHECK_INT((int)zap_frames[7].index, 100);
    CHECK_INT((int)chain_frames[5].index, 105);
    CHECK_PTR(described.frames, sparkles_frames);
    CHECK_FLOAT(described.depth, -6.0F);
    CHECK_INT(set_flags, SPRITE_MOVES);
    erobo_effects_start(&boss);
    CHECK_INT(made, 2);
    CHECK_INT(bound, 3); /* the sparks' textures again, but no more */
    erobo_effects_end();
    CHECK_INT(killed, 2);
    CHECK_PTR(glow_task, NULL);
    CHECK_PTR(sparkles_task, NULL);
    erobo_effects_end();
    CHECK_INT(killed, 2);
}

TEST(without_tasks_their_modes_go_nowhere)
{
    NJS_POINT3 points[2];

    begin();
    no_tasks = TRUE;
    erobo_effects_start(&boss);
    CHECK_INT(allocated, 0);
    erobo_glow_set_mode(EROBO_GLOW_IN);
    erobo_sparkles_set_mode(EROBO_SPARKLES_IN);
    erobo_sparkles_set_points(points);
    erobo_zap_create(&at, 5.0F);
    CHECK_INT(allocated, 0);
}

/* ---- the glow ----------------------------------------------------------- */

TEST(the_glow_brightens_and_fades_by_its_mode)
{
    static const struct {
        int mode;
        Float from, to;
        int after;
    } cases[] = {{EROBO_GLOW_STILL, 0.5F, 0.5F, EROBO_GLOW_STILL},
                 {EROBO_GLOW_IN, 0.0F, 0.02F, EROBO_GLOW_IN},
                 {EROBO_GLOW_IN, 0.59F, 0.6F, EROBO_GLOW_IN},
                 {EROBO_GLOW_IN, 1.0F, 0.6F, EROBO_GLOW_IN}, /* at once */
                 {EROBO_GLOW_BRIGHT, 0.6F, 0.7F, EROBO_GLOW_BRIGHT},
                 {EROBO_GLOW_BRIGHT, 0.95F, 1.0F, EROBO_GLOW_BRIGHT},
                 {EROBO_GLOW_OUT, 0.6F, 0.56F, EROBO_GLOW_OUT},
                 {EROBO_GLOW_OUT, 0.03F, 0.0F, EROBO_GLOW_STILL}};
    int i;

    for (i = 0; i < 8; i++) {
        begin_effects();
        CHECK_FLOAT(GLOW->alpha, 0.0F);
        GLOW->alpha = cases[i].from;
        erobo_glow_set_mode(cases[i].mode);
        STEP_CHILD(0);
        CHECK_NEAR(GLOW->alpha, cases[i].to, 1e-5F);
        CHECK_INT(GLOW->mode, cases[i].after);
        CHECK_INT(glows, cases[i].to > 0.0F);
        if (glows) {
            CHECK_FLOAT(seen_alpha, GLOW->alpha);
        }
    }
}

TEST(the_glow_follows_him_through_three_textures)
{
    static const int shown[] = {18, 19, 17, 18};
    int i;

    begin_effects();
    GLOW->alpha = 0.5F;
    for (i = 0; i < 4; i++) {
        STEP_CHILD(0);
        CHECK_INT((int)glow_paint.attr_texId, shown[i]);
    }
    boss_body.pos.x = 77.0F;
    children[0].task.draw(&children[0].task);
    CHECK_FLOAT(effect_at.x, 77.0F);
    CHECK_INT(glows, 5);
    frame_step = 1;
    STEP_CHILD(0);
    CHECK_INT(glows, 5);
}

/* ---- the sparkles ------------------------------------------------------- */

TEST(the_sparkles_grow_and_shrink_by_their_mode)
{
    static const struct {
        int mode;
        Float from, to;
        int after, drawn;
    } cases[] = {{EROBO_SPARKLES_HIDDEN, 0.5F, 0.5F, EROBO_SPARKLES_HIDDEN, 0},
                 {EROBO_SPARKLES_IN, 0.0F, 0.04F, EROBO_SPARKLES_IN, 2},
                 {EROBO_SPARKLES_IN, 0.98F, 1.0F, EROBO_SPARKLES_IN, 2},
                 {EROBO_SPARKLES_OUT, 0.5F, 0.48F, EROBO_SPARKLES_OUT, 2},
                 {EROBO_SPARKLES_OUT, 0.01F, 0.0F, EROBO_SPARKLES_HIDDEN, 0}};
    NJS_POINT3 points[2] = {{1.0F, 0.0F, 0.0F}, {2.0F, 0.0F, 0.0F}};
    int i;

    for (i = 0; i < 5; i++) {
        struct sparkles *sparkles = &room[1].sparkles;

        begin_effects();
        CHECK_FLOAT(sparkles->scale, 0.0F);
        CHECK_PTR(sparkles->points, NULL);
        erobo_sparkles_set_points(points);
        erobo_sparkles_set_mode(cases[i].mode);
        sparkles->scale = cases[i].from;
        STEP_CHILD(1);
        CHECK_NEAR(sparkles->scale, cases[i].to, 1e-5F);
        CHECK_INT(sparkles->mode, cases[i].after);
        CHECK_INT(sprites, cases[i].drawn);
        if (sprites) {
            CHECK_FLOAT(seen_scale, sparkles->scale);
            CHECK_FLOAT(sprite_at[0].x, 1.0F);
            CHECK_FLOAT(sprite_at[1].x, 2.0F);
        }
        frame_step = 1;
        children[1].task.draw(&children[1].task);
        CHECK_INT(sprites, cases[i].drawn);
    }
}

/* ---- the zaps ----------------------------------------------------------- */

TEST(a_zap_lasts_eight_frames)
{
    int i;

    begin();
    zap_bind();
    erobo_zap_create(&at, 7.0F);
    children[0].task.draw(&children[0].task);
    CHECK_INT(lines, 1);
    CHECK_INT((int)line_texture, 107);
    CHECK_FLOAT(line_width[0], 3.0F);
    frame_step = 1;
    STEP_CHILD(0);
    children[0].task.draw(&children[0].task);
    CHECK_INT(lines, 1);
    CHECK_INT((int)room[0].zap.frame, 0); /* it plays by frames, not steps */
    frame_step = 0;
    for (i = 1; i < 8; i++) {
        lines = 0;
        STEP_CHILD(0);
        CHECK_INT(lines, 1);
        CHECK_INT((int)line_texture, 107 - i);
    }
    CHECK_INT(killed, 0);
    STEP_CHILD(0);
    CHECK_INT(killed, 1);
    CHECK_INT(lines, 1);
}

TEST(a_zap_joins_two_points_round_him)
{
    static const struct {
        Float rolls[4]; /* its height, its turn, its second's turn and rise */
        NJS_POINT3 from, to;
    } cases[] = {{{0.5F, 0.0F, 0.5F, 0.5F},
                  {17.0F, 21.0F, 30.0F},
                  {17.0F, 21.0F, 30.0F}},
                 {{0.0F, 0.25F, 0.0F, 0.0F},
                  {10.0F, 12.0F, 37.0F},
                  {13.5F, 5.0F, 36.062F}},
                 {{0.5F, 0.5F, 0.75F, 0.75F},
                  {3.0F, 21.0F, 30.0F},
                  {3.239F, 24.5F, 28.188F}}};
    struct zap *zap = &room[0].zap;
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        memcpy(rolls, cases[i].rolls, sizeof cases[i].rolls);
        erobo_zap_create(&at, 7.0F);
        CHECK_NEAR(zap->ends[0].x, cases[i].from.x, 1e-2F);
        CHECK_NEAR(zap->ends[0].y, cases[i].from.y, 1e-2F);
        CHECK_NEAR(zap->ends[0].z, cases[i].from.z, 1e-2F);
        CHECK_NEAR(zap->ends[1].x, cases[i].to.x, 1e-2F);
        CHECK_NEAR(zap->ends[1].y, cases[i].to.y, 1e-2F);
        CHECK_NEAR(zap->ends[1].z, cases[i].to.z, 1e-2F);
    }
}

/* ---- the chains --------------------------------------------------------- */

TEST(a_chain_is_drawn_link_by_link)
{
    NJS_POINT3 from = {0.0F, 0.0F, 0.0F}, to = {30.0F, -60.0F, 0.0F};

    begin();
    erobo_chain_draw(&from, &to, 0, 3, 0.5F);
    CHECK_INT(lines, 3);
    CHECK_FLOAT(line_from[0].x, 0.0F);
    CHECK_NEAR(line_to[0].x, 10.0F, 1e-4F);
    CHECK_NEAR(line_from[2].y, -40.0F, 1e-3F);
    CHECK_NEAR(line_to[2].y, -60.0F, 1e-3F);
    CHECK_FLOAT(line_width[0], 1.5F);
    CHECK_FLOAT(line_width[1], 1.5F);
    lines = 0;
    erobo_chain_draw(&from, &to, 0, -1, 1.0F); /* no count draws none */
    CHECK_INT(lines, 0);
}

TEST(a_chain_has_twelve_looks)
{
    int i;

    begin();
    chain_bind();
    for (i = 0; i < 30; i++) {
        lines = 0;
        erobo_chain_draw(&at, &at, i, 1, 1.0F);
        CHECK_INT((int)line_texture, 100 + ((i % 12) / 2));
        CHECK_PTR(line_quad, &chain_halves[i % 2]);
    }
}

/* ---- the scattered effects ---------------------------------------------- */

TEST(lightning_and_puffs_strike_near)
{
    static const struct {
        Float share, off, height;
    } cases[] = {{0.0F, -4.0F, -8.0F}, {0.5F, 0.0F, 1.0F}, {0.75F, 2.0F, 5.5F}};
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        roll_all(cases[i].share);
        erobo_lightning_create(&at, 4.0F);
        CHECK_NEAR(effect_at.x, 10.0F + cases[i].off, 1e-3F);
        CHECK_NEAR(effect_at.y, 20.0F + cases[i].height, 1e-3F);
        CHECK_NEAR(effect_at.z, 30.0F + cases[i].off, 1e-3F);
        erobo_bomb_create(&at, 8.0F, 0.7F);
        CHECK_NEAR(effect_at.x, 10.0F + (2.0F * cases[i].off), 1e-3F);
        CHECK_NEAR(effect_at.y, 20.0F + cases[i].height, 1e-3F);
        CHECK_NEAR(effect_at.z, 30.0F + (2.0F * cases[i].off), 1e-3F);
        CHECK_FLOAT(seen_scale, 0.7F);
    }
}

TEST(dust_sets_off_any_way)
{
    begin();
    roll_all(0.0F);
    erobo_dust_create(&at, 1.5F);
    CHECK_INT(dusts, 1);
    CHECK_FLOAT(dusted.pos.x, 9.0F);
    CHECK_FLOAT(dusted.pos.y, 20.0F);
    CHECK_FLOAT(dusted.pos.z, 29.0F);
    CHECK_FLOAT(dusted.speed.x, -1.0F);
    CHECK_FLOAT(dusted.speed.y, -1.0F);
    CHECK_FLOAT(dusted.scale, 1.5F);
    roll_all(0.75F);
    erobo_dust_create(&at, 1.0F);
    CHECK_FLOAT(dusted.pos.x, 10.5F);
    CHECK_FLOAT(dusted.speed.z, 0.5F);
}

TEST(only_a_beam_with_length_is_made)
{
    begin();
    erobo_beams_create(&at, 0.0F, 0x77);
    erobo_beams_create(&at, -5.0F, 0x77);
    CHECK_INT(beamed, 0);
    erobo_beams_create(&at, 60.0F, 0x77);
    CHECK_INT(beamed, 1);
    CHECK_FLOAT(seen_length, 60.0F);
}

TEST(a_spark_takes_its_own_scale)
{
    struct sprite sprite;

    begin();
    erobo_spark_set(&sprite, &at, 0.3F, SPRITE_MOVES);
    CHECK_FLOAT(described.scale, 0.3F);
    CHECK_PTR(described.frames, spark_frames);
    CHECK_FLOAT(described.depth, -3.0F);
    CHECK_INT(set_flags, SPRITE_MOVES);
}

TEST(his_last_explosion_lasts_330_steps)
{
    begin();
    CHECK_INT(erobo_explosion_start(&at), 330);
    CHECK_PTR(blown.pos, &at);
    CHECK_INT(blown.flags, 0);
    CHECK_INT(blown.beam_end, 300);
    CHECK_FLOAT(blown.beam_length, 130.0F);
    CHECK_INT(blown.grow_start, 200);
    CHECK_INT(blown.grow_end, 250);
    CHECK_INT(blown.fade_start, 300);
    CHECK_INT(blown.end, 330);
    CHECK_FLOAT(blown.size, 30.0F);
}
