/* src/effect/effect.c: the barriers and the invincibility a player wears */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "effect/effect.c"
#undef rand

#include "fakes/xmtrx.h"

#define UNIT (RAND_MAX + 1)
#define OFTEN (UNIT - 1)
#define TASKS 16

static NJS_MATRIX stack[8];
static struct task root, children[TASKS];
static struct task_work root_work, child_works[TASKS], player;
static struct player record;
static int made, kills, steps, sounds, untimed;
static Bool no_room, rewound;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_PTR(parent, &root);
    CHECK(made < TASKS);
    if (no_room) {
        return NULL;
    }
    memset(&children[made], 0, sizeof children[0]);
    memset(&child_works[made], 0, sizeof child_works[0]);
    children[made].step = step;
    children[made].work = &child_works[made];
    children[made].parent = parent;
    return &children[made++];
}

void task_kill(struct task *task)
{
    kills++;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, &root);
    steps++;
}

struct player *player_get(Uint8 slot)
{
    CHECK_INT(slot, 0);
    return &record;
}

int sound_play(int sound, int a, int b, int c)
{
    CHECK_INT(sound, SE_BARRIER);
    CHECK_INT(a, 0);
    CHECK_INT(b, 0);
    CHECK_INT(c, 0);
    sounds++;
    return 0;
}

int present_rewound(const struct task *task)
{
    return rewound;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

/* what is drawn */
#define DRAWS 8
static struct {
    NJS_MODEL *model; /* null for the bolt */
    NJS_TEXLIST *texture;
    NJS_POINT3 at;
    NJS_VECTOR y;
    Float shade, shade_a;
} drawn[DRAWS];
static int draws, source_now, destination_now;
static NJS_TEXLIST *texture_now;
static Float material[4];
static NJS_COLOR bolt_uv[4];
static NJS_COLOR bolt_col[4];

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texture_now = list;
    return 1;
}

Sint32 njSetTextureNum(Uint32 num)
{
    CHECK_INT(num, 0);
    return 1;
}

void njColorBlendingMode(Int target, Int mode)
{
    *(target == NJD_SOURCE_COLOR ? &source_now : &destination_now) = mode;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    material[0] = a;
    material[1] = r;
    material[2] = g;
    material[3] = b;
}

static void draw(NJS_MODEL *model)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR up = {0.0F, 1.0F, 0.0F};

    CHECK(draws < DRAWS);
    drawn[draws].model = model;
    drawn[draws].texture = texture_now;
    drawn[draws].shade_a = material[0];
    drawn[draws].shade = material[1];
    CHECK_FLOAT(material[2], material[1]);
    CHECK_FLOAT(material[3], material[1]);
    njCalcPoint(NULL, &zero, &drawn[draws].at);
    njCalcVector(NULL, &up, &drawn[draws++].y);
}

void njSimpleDrawModel(NJS_MODEL *model)
{
    draw(model);
}

void njDrawTriangle3D(NJS_POINT3COL *p, Int n, Uint32 atr)
{
    CHECK_PTR(p->p, bolt_points);
    CHECK_INT(p->num, 4);
    CHECK_INT(n, 2);
    CHECK_INT(atr, NJD_USE_TEXTURE | NJD_TRANSPARENT | NJD_FILL |
                       NJD_DRAW_CONNECTED);
    CHECK_INT(source_now, NJD_COLOR_BLENDING_ONE);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_ONE);
    memcpy(bolt_uv, p->tex, sizeof bolt_uv);
    memcpy(bolt_col, p->col, sizeof bolt_col);
    draw(NULL);
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.001F);
    CHECK_NEAR(point->y, y, 0.001F);
    CHECK_NEAR(point->z, z, 0.001F);
}

static void setup(void)
{
    memset(&root, 0, sizeof root);
    memset(&root_work, 0, sizeof root_work);
    memset(&player, 0, sizeof player);
    memset(&record, 0, sizeof record);
    memset(material, 0, sizeof material);
    root.work = &root_work;
    EFFECT(&root_work)->player = 1;
    player_work[0] = NULL;
    player_work[1] = &player;
    player.pos.x = 10.0F;
    player.pos.y = 20.0F;
    player.pos.z = 30.0F;
    player.scl.x = 2.0F;
    record.consts.height = 5.0F;
    record.effects = PLAYER_BARRIER | PLAYER_MAGNETIC_BARRIER;
    made = kills = steps = sounds = draws = untimed = 0;
    random_count = random_next = 0;
    no_room = rewound = FALSE;
    frame_step = 0;
    frame_later_draws = frame_redrawing = FALSE;
    source_now = destination_now = -1;
    njInitMatrix(stack, 8, 0);
}

/* the two barriers start and go on alike */
static void barriers(void (*start)(struct task *task),
                     void (*step)(struct task *task),
                     void (*spark)(struct task *task),
                     void (*spark_draw)(struct task *task), int effect)
{
    setup();
    start(&root);
    CHECK_INT(sounds, 1);
    CHECK_PTR(root.step, step);
    CHECK_INT(root.destructor != NULL, 1);
    root.destructor(&root);
    CHECK_INT(steps, 1);
    CHECK_INT(made, 0);
    CHECK_FLOAT(root_work.scl.x, 2.0F);
    CHECK_FLOAT(root_work.scl.y, 6.0F);
    check_point(&root_work.pos, 10.0F, 26.0F, 30.0F);
    /* it leans with the player, by x and then z */
    player.ang.z = 0x4000;
    root.step(&root);
    check_point(&root_work.pos, 4.0F, 20.0F, 30.0F);
    player.ang.x = 0x4000;
    root.step(&root);
    check_point(&root_work.pos, 10.0F, 20.0F, 36.0F);
    CHECK_INT(_stack_size_, 1);
    /* a spark, on more than 0.7 */
    random_count = 3;
    randoms[0] = OFTEN;
    randoms[1] = 100;
    randoms[2] = 300;
    root.step(&root);
    CHECK_INT(made, 1);
    CHECK_PTR(children[0].step, spark);
    CHECK_PTR(children[0].draw, spark_draw);
    CHECK_INT(child_works[0].ang.x, 200);
    CHECK_INT(child_works[0].ang.y, 600);
    random_next = 0;
    randoms[0] = (int)(UNIT * 0.69F);
    root.step(&root);
    CHECK_INT(made, 1);
    random_next = 0;
    randoms[0] = OFTEN;
    no_room = TRUE;
    root.step(&root);
    CHECK_INT(steps, 6);
    /* its end */
    CHECK_INT(kills, 0);
    record.effects = ~effect;
    root.step(&root);
    CHECK_INT(kills, 1);
    record.effects = effect;
    player_work[1] = NULL;
    root.step(&root);
    CHECK_INT(kills, 2);
    CHECK_INT(steps, 6);
}

TEST(the_barriers)
{
    barriers(barrier_start, barrier_step, barrier_spark_step,
             barrier_spark_draw, PLAYER_BARRIER);
    barriers(magnetic_barrier_start, magnetic_barrier_step, magnetic_spark_step,
             magnetic_spark_draw, PLAYER_MAGNETIC_BARRIER);
}

/* a child of the root, stepped by hand */
static struct task *spark_make(void (*step)(struct task *task))
{
    setup();
    root_work.pos.x = 1.0F;
    root_work.pos.y = 2.0F;
    root_work.pos.z = 3.0F;
    root_work.scl.y = 10.0F;
    return task_create_child(TASK_WORK, step, &root);
}

TEST(a_magnetic_spark_flickers_and_fades)
{
    struct task *task = spark_make(magnetic_spark_step);
    struct task_work *work = task->work;
    int i;

    SPARK(work)->fade = 1.0F;
    random_count = 2;
    randoms[0] = (UNIT / 16) * 5;
    randoms[1] = (UNIT / 3 * 2) + 2;
    for (i = 0; i < 11; i++) {
        SPARK(work)->bolt = SPARK(work)->flash = 9;
        draws = 0;
        task->step(task);
        CHECK_INT(SPARK(work)->bolt, 5);
        CHECK_INT(SPARK(work)->flash, 2);
        CHECK_FLOAT(SPARK(work)->fade, 1.0F);
        CHECK_INT(draws, 2);
    }
    check_point(&work->pos, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(work->scl.x, 2.0F);
    CHECK_INT(random_next, 22);
    for (i = 1; i <= 20; i++) {
        draws = 0;
        task->step(task);
        CHECK_NEAR(SPARK(work)->fade, 0.5F - (0.025F * (Float)i), 0.0001F);
    }
    CHECK_INT(random_next, 22);
    SPARK(work)->fade = 0.0F;
    draws = 0;
    task->step(task);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 0);
}

TEST(a_magnetic_spark_draws)
{
    struct task *task = spark_make(magnetic_spark_step);
    struct task_work *work = task->work;
    int i;

    work->pos.x = 7.0F;
    work->scl.x = 3.0F;
    work->ang.x = 0x4000;
    work->ang.y = 0x4000;
    SPARK(work)->fade = 0.25F;
    SPARK(work)->bolt = 7;
    SPARK(work)->flash = 2;
    task_kill(NULL);
    njPushMatrix(NULL);
    magnetic_spark_draw(task);
    CHECK_INT(_stack_size_, 2);
    njPopMatrix(1);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].model, &magnetic_spark_model);
    CHECK_PTR(drawn[0].texture, &flash_textures[2]);
    CHECK_FLOAT(drawn[0].shade, -0.75F);
    CHECK_FLOAT(drawn[0].shade_a, 0.0F);
    check_point(&drawn[0].at, 7.0F, 0.0F, 0.0F);
    check_point(&drawn[0].y, 3.0F, 0.0F, 0.0F);
    CHECK_PTR(drawn[1].model, NULL);
    CHECK_PTR(drawn[1].texture, &bolt_textures[3]);
    CHECK_FLOAT(drawn[1].shade, 0.0F);
    check_point(&drawn[1].y, 3.0F, 0.0F, 0.0F);
    for (i = 0; i < 4; i++) {
        CHECK_INT(bolt_uv[i].tex.u, 128 + (i & 1 ? 127 : 0));
        CHECK_INT(bolt_uv[i].tex.v, i < 2 ? 0 : 255);
        CHECK_INT(bolt_col[i].argb.r, 63);
        CHECK_INT(bolt_col[i].argb.g, 63);
        CHECK_INT(bolt_col[i].argb.b, 63);
    }
    SPARK(work)->bolt = 4;
    magnetic_spark_draw(task);
    CHECK_PTR(drawn[3].texture, &bolt_textures[2]);
    CHECK_INT(bolt_uv[0].tex.u, 0);
    CHECK_INT(bolt_uv[1].tex.u, 127);
    CHECK_INT(bolt_uv[2].tex.u, 0);
    CHECK_INT(bolt_uv[3].tex.u, 127);
    CHECK_INT(_stack_size_, 1);
    draws = 0;
    SPARK(work)->bolt = 5;
    magnetic_spark_draw(task);
    CHECK_PTR(drawn[1].texture, &bolt_textures[2]);
    CHECK_INT(bolt_uv[0].tex.u, 128);
    frame_step = 1;
    magnetic_spark_draw(task);
    CHECK_INT(draws, 2);
}

/* a spark of either other kind lives count steps, on two of each texture */
static void sparks(void (*step)(struct task *task),
                   void (*draws_it)(struct task *task), NJS_MODEL *model,
                   NJS_TEXLIST *textures, int count, int mask)
{
    struct task *task = spark_make(step);
    struct task_work *work = task->work;
    int i;

    work->ang.x = work->ang.y = 0x4000;
    for (i = 0; i < count; i++) {
        CHECK_INT(work->tick, i);
        draws = 0;
        step(task);
        CHECK_INT(draws, 1);
        CHECK_PTR(drawn[0].model, model);
        CHECK_PTR(drawn[0].texture, &textures[(i / 2) & mask]);
    }
    check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
    check_point(&drawn[0].y, 2.0F, 0.0F, 0.0F);
    CHECK_INT(kills, 0);
    CHECK_INT(_stack_size_, 1);
    /* the second picture draws what the last step drew */
    frame_redrawing = TRUE;
    draws = 0;
    draws_it(task);
    CHECK_PTR(drawn[0].texture, &textures[((count - 1) / 2) & mask]);
    work->tick = 6;
    draws_it(task);
    CHECK_PTR(drawn[1].texture, &textures[2]);
    rewound = TRUE;
    draws_it(task);
    CHECK_PTR(drawn[2].texture, &textures[3]);
    frame_redrawing = rewound = FALSE;
    draws_it(task);
    CHECK_PTR(drawn[3].texture, &textures[3]);
    frame_step = 1;
    draws_it(task);
    CHECK_INT(draws, 4);
    work->tick = count;
    step(task);
    CHECK_INT(kills, 1);
    CHECK_INT(work->tick, count);
}

TEST(the_other_sparks)
{
    sparks(barrier_spark_step, barrier_spark_draw, &barrier_spark_model,
           barrier_spark_textures, 30, 0xff);
    sparks(invincibility_spark_step, invincibility_spark_draw,
           &invincibility_spark_model, invincibility_spark_textures, 32, 7);
}

TEST(invincibility_lasts)
{
    int i;

    setup();
    record.effects = 0;
    invincibility_start(&root);
    CHECK_INT(sounds, 0);
    CHECK_PTR(root.step, invincibility_step);
    CHECK_PTR(root.draw, invincibility_redraw);
    root.destructor(&root);
    check_point(&root_work.pos, 10.0F, 26.0F, 30.0F);
    CHECK_INT((Uint16)record.effects, PLAYER_INVINCIBLE);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].model, &invincibility_ball_model);
    CHECK_PTR(drawn[0].texture, &invincibility_ball_texture);
    check_point(&drawn[0].at, 10.0F, 26.0F, 30.0F);
    check_point(&drawn[0].y, 0.0F, 2.0F, 0.0F);
    for (i = 1; i < 1261; i++) {
        draws = 0;
        root.step(&root);
        CHECK_INT(kills, 0);
    }
    CHECK_INT(steps, 1261);
    CHECK_INT(random_next, 0);
    record.effects |= PLAYER_BARRIER;
    root.step(&root);
    CHECK_INT(kills, 1);
    CHECK_INT(steps, 1261);
    CHECK_INT(record.effects, PLAYER_BARRIER);
    EFFECT(&root_work)->timer = 0;
    player_work[1] = NULL;
    record.effects = PLAYER_INVINCIBLE;
    root.step(&root);
    CHECK_INT(kills, 2);
    CHECK_INT(record.effects, 0);
}

TEST(invincibilitys_sparks)
{
    setup();
    random_count = 5; /* a spark, none, and a spark */
    randoms[0] = OFTEN;
    randoms[1] = 50;
    randoms[2] = 70;
    randoms[3] = UNIT / 2;
    randoms[4] = OFTEN;
    invincibility_step(&root);
    CHECK_INT(made, 2);
    CHECK_PTR(children[1].step, invincibility_spark_step);
    CHECK_PTR(children[1].draw, invincibility_spark_draw);
    CHECK_INT(child_works[0].ang.x, 100);
    CHECK_INT(child_works[0].ang.y, 140);
    no_room = TRUE;
    random_next = 0;
    random_count = 1;
    invincibility_step(&root);
    CHECK_INT(random_next, 3);
    CHECK_INT(made, 2);
}

TEST(when_the_ball_draws)
{
    setup();
    root_work.ang.x = root_work.ang.y = 0x4000;
    root_work.scl.x = 1.0F;
    invincibility_draw(&root);
    check_point(&drawn[0].y, 1.0F, 0.0F, 0.0F);
    CHECK_INT(untimed, 0);
    CHECK_INT(_stack_size_, 1);
    invincibility_redraw(&root);
    CHECK_INT(draws, 1);
    frame_redrawing = TRUE;
    invincibility_redraw(&root);
    CHECK_INT(draws, 2);
    frame_later_draws = TRUE;
    invincibility_redraw(&root);
    CHECK_INT(draws, 2);
    frame_step = 1;
    invincibility_draw(&root);
    CHECK_INT(draws, 3);
    frame_later_draws = FALSE;
    invincibility_draw(&root);
    CHECK_INT(draws, 3);
}
