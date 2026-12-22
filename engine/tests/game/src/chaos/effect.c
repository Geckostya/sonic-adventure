/* src/chaos/effect.c: the Chaos fights' sparks, flashes, trails, drops,
 * spots, pulses and fades */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "chaos/effect.c"
#undef rand

#include "fakes/xmtrx.h"

#define HALF ((RAND_MAX + 1) / 2)
#define TASKS 400

static NJS_MATRIX stack[8];
static struct task tasks[TASKS];
static struct task_work works[TASKS], camera, boss;
static struct task_motion motions[TASKS];
static Float speeds[TASKS][8];
static int made, destroys, untimed, blocks_left;
static struct task *destroyed;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task;

    if (made >= TASKS) {
        return NULL;
    }
    task = &tasks[made];
    memset(task, 0, sizeof *task);
    memset(&works[made], 0, sizeof works[0]);
    memset(&motions[made], 0, sizeof motions[0]);
    task->work = flags & TASK_WORK ? &works[made] : NULL;
    task->motion = flags & TASK_MOTION ? &motions[made] : NULL;
    task->step = step;
    CHECK_INT(level, step == chaos_sparks_draw || step == chaos_trail_draw ? 6
                     : step == chaos_pulse_step                            ? 2
                     : step == chaos_fade_step                             ? 0
                                                                           : 5);
    made++;
    return task;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_PTR(parent, &tasks[TASKS - 1]);
    return task_create(flags, 0, step);
}

void task_destroy(struct task *task)
{
    destroys++;
    destroyed = task;
    if (task->destructor != NULL) {
        task->destructor(task);
    }
}

void *heap_alloc(int size)
{
    CHECK_INT(size, 24);
    if (blocks_left <= 0) {
        return NULL;
    }
    return speeds[--blocks_left];
}

static struct fade fade_block;

void *heap_calloc(int count, int size)
{
    CHECK_INT(count * size, sizeof fade_block);
    memset(&fade_block, 0, sizeof fade_block);
    return &fade_block;
}

void sprite_init(NJS_SPRITE *sprite, NJS_TEXLIST *texlist, NJS_TEXANIM *anim)
{
    CHECK_PTR(texlist, &chaos_effect_texlist);
    sprite->tanim = anim;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

/* the sprites drawn */
#define DRAWS 300
static struct {
    NJS_SPRITE *sprite;
    Int frame;
    Uint32 attr;
    NJS_ARGB color;
    int source, destination;
    NJS_POINT3 at;
    NJS_VECTOR x, y, z;
} drawn[DRAWS];
static int draws, source_now, destination_now;
static NJS_ARGB color_now;

void njColorBlendingMode(Int target, Int mode)
{
    *(target == NJD_SOURCE_COLOR ? &source_now : &destination_now) = mode;
}

void njSetConstantMaterial(NJS_ARGB *color)
{
    color_now = *color;
}

void njControl3D(Uint32 flag)
{
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR axis[3] = {
        {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}};

    CHECK(draws < DRAWS);
    CHECK_INT(untimed, 1);
    drawn[draws].sprite = sprite;
    drawn[draws].frame = n;
    drawn[draws].attr = attr;
    drawn[draws].color = color_now;
    drawn[draws].source = source_now;
    drawn[draws].destination = destination_now;
    njCalcPoint(NULL, &zero, &drawn[draws].at);
    njCalcVector(NULL, &axis[0], &drawn[draws].x);
    njCalcVector(NULL, &axis[1], &drawn[draws].y);
    njCalcVector(NULL, &axis[2], &drawn[draws++].z);
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

static void check_color(const NJS_ARGB *color, Float a, Float r, Float g,
                        Float b)
{
    CHECK_NEAR(color->a, a, 0.001F);
    CHECK_NEAR(color->r, r, 0.001F);
    CHECK_NEAR(color->g, g, 0.001F);
    CHECK_NEAR(color->b, b, 0.001F);
}

static void setup(void)
{
    memset(tasks, 0, sizeof tasks);
    memset(&camera, 0, sizeof camera);
    memset(&boss, 0, sizeof boss);
    camera_work = &camera;
    boss_work = &boss;
    made = destroys = draws = untimed = random_count = random_next = 0;
    blocks_left = TASKS;
    frame_step = 0;
    frame_later_draws = FALSE;
    source_now = destination_now = -1;
    njInitMatrix(stack, 8, 0);
    chaos_effect_init();
}

/* what a draw leaves behind it */
static void check_after(void)
{
    CHECK_INT(untimed, 0);
    CHECK_INT(_stack_size_, 1);
    CHECK_FLOAT(color_now.a, 1.0F);
}

TEST(the_effects_start)
{
    setup();
    CHECK_PTR(chaos_flash_sprite.tanim, chaos_flash_texanims);
    CHECK_PTR(chaos_trail_sprite.tanim, chaos_trail_texanims);
    CHECK_PTR(chaos_spark_sprite.tanim, chaos_spark_texanim);
    CHECK_PTR(chaos_drop_sprite.tanim, chaos_drop_texanim);
    CHECK_PTR(chaos_spot_sprite.tanim, chaos_spot_texanim);
    CHECK_FLOAT(chaos_flash_scale, 1.3F);
    CHECK_FLOAT(chaos_trail_scale, 1.3F);
    CHECK_FLOAT(chaos_spark_scale, 1.0F);
    CHECK_FLOAT(chaos_spark_speed, 0.2F);
    chaos_effect_set_sizes(2.0F, 3.0F, 4.0F, 5.0F);
    CHECK_FLOAT(chaos_flash_scale, 2.0F);
    CHECK_FLOAT(chaos_trail_scale, 3.0F);
    CHECK_FLOAT(chaos_spark_scale, 4.0F);
    CHECK_FLOAT(chaos_spark_speed, 5.0F);
    chaos_effect_set_sizes(0.0F, -1.0F, 0.0F, -2.0F);
    CHECK_FLOAT(chaos_flash_scale, 2.0F);
    CHECK_FLOAT(chaos_trail_scale, 3.0F);
    CHECK_FLOAT(chaos_spark_scale, 4.0F);
    CHECK_FLOAT(chaos_spark_speed, 5.0F);
    chaos_effect_set_sizes(0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_FLOAT(chaos_trail_scale, 3.0F);
    CHECK_FLOAT(chaos_spark_speed, 5.0F);
}

TEST(a_flash_follows_its_point)
{
    static NJS_POINT3 target = {1.0F, 2.0F, 3.0F};
    int i;

    setup();
    chaos_effect_flash(&target);
    CHECK_INT(made, 1);
    camera.ang.y = 0x4000;
    for (i = 1; i <= 19; i++) {
        target.x += 1.0F;
        tasks[0].step(&tasks[0]);
        CHECK_INT(draws, i);
        CHECK_INT(drawn[i - 1].frame, i * 3 / 4);
        check_point(&drawn[i - 1].at, target.x, 2.0F, 3.0F);
    }
    CHECK_PTR(drawn[0].sprite, &chaos_flash_sprite);
    CHECK_INT(drawn[0].attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    CHECK_INT(drawn[0].source, NJD_COLOR_BLENDING_ONE);
    CHECK_INT(drawn[0].destination, NJD_COLOR_BLENDING_ONE);
    check_color(&drawn[0].color, 0.5F, -0.5F, -0.5F, -0.5F);
    check_point(&drawn[0].z, 1.8F, 0.0F, 0.0F);
    check_point(&drawn[0].y, 0.0F, 1.8F, 0.0F);
    check_after();
    CHECK_INT(source_now, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(destroys, 0);
    tasks[0].step(&tasks[0]);
    CHECK_INT(destroys, 1);
    CHECK_INT(draws, 19);
    made = TASKS;
    chaos_effect_flash(&target);
}

TEST(a_flash_turns_to_the_camera)
{
    static NJS_POINT3 target;

    setup();
    chaos_effect_flash(&target);
    camera.ang.x = 0x4000;
    camera.ang.y = 0x4000;
    works[0].scl.x = 0.5F;
    tasks[0].step(&tasks[0]);
    /* x first, then y */
    check_point(&drawn[0].x, 0.0F, 0.0F, -1.0F);
    check_point(&drawn[0].y, 1.0F, 0.0F, 0.0F);
    check_point(&drawn[0].z, 0.0F, -1.0F, 0.0F);
    frame_step = 1;
    tasks[0].step(&tasks[0]);
    CHECK_INT(draws, 1);
    frame_later_draws = TRUE;
    tasks[0].step(&tasks[0]);
    CHECK_INT(draws, 2);
}

/* a trail of one spark */
static struct task *spark_make(void)
{
    NJS_POINT3 at = {10.0F, 20.0F, 30.0F};
    struct task *task;

    chaos_effect_trail(&at, &at, 1);
    CHECK_INT(made, 2);
    task = &tasks[1];
    CHECK_PTR(task->step, chaos_spark_step);
    return task;
}

TEST(a_spark_flies_out)
{
    struct task *task;
    Float scale;
    int i;

    setup();
    task = spark_make();
    random_count = 4;
    randoms[0] = 0;
    randoms[1] = HALF;
    randoms[2] = HALF + (HALF / 2);
    randoms[3] = HALF;
    task->step(task);
    check_point(&works[1].pos, 13.5F, 20.0F, 28.25F);
    CHECK_FLOAT(works[1].scl.x, 1.0F);
    CHECK_FLOAT(SPARK(&works[1])->fade, 1.0F);
    scale = 2.5F * 0.2F / 21.0F;
    CHECK_NEAR(((NJS_VECTOR *)task->extra)->x, 3.5F * scale, 0.0001F);
    CHECK_NEAR(((NJS_VECTOR *)task->extra)->y, 0.0F, 0.0001F);
    CHECK_NEAR(((NJS_VECTOR *)task->extra)->z, -1.75F * scale, 0.0001F);
    CHECK_INT(chaos_spark_count, 0);
    for (i = 1; destroys == 0; i++) {
        CHECK(i < 25);
        task->step(task);
        CHECK_NEAR(works[1].pos.x, 13.5F + (3.5F * scale * (Float)i), 0.001F);
        CHECK_NEAR(SPARK(&works[1])->fade, 1.0F - (0.05F * (Float)i), 0.001F);
    }
    CHECK(i == 21 || i == 22); /* 20 steps, by how 0.05 rounds */
    CHECK_INT(chaos_spark_count, i - 2);
    CHECK_NEAR(works[1].scl.x, i == 21 ? 0.12158F : 0.10942F, 0.001F);
    setup();
    task = spark_make();
    blocks_left = 0;
    task->step(task);
    CHECK_INT(destroys, 1);
}

TEST(a_sparks_way_out)
{
    struct task *task;
    NJS_VECTOR *speed;
    Float scale = 2.5F * 0.2F / 21.0F;

    setup();
    task = spark_make();
    random_count = 4;
    randoms[0] = HALF / 2;
    randoms[1] = HALF + (HALF / 2);
    randoms[2] = 0;
    randoms[3] = HALF;
    task->step(task);
    check_point(&works[1].pos, 11.75F, 18.25F, 33.5F);
    speed = task->extra;
    CHECK_NEAR(speed->x, 1.75F * scale, 0.0001F);
    CHECK_NEAR(speed->y, -1.75F * scale, 0.0001F);
    CHECK_NEAR(speed->z, 3.5F * scale, 0.0001F);
    /* one that has just faded out ends */
    SPARK(&works[1])->fade = SPARK_FADE;
    task->step(task);
    CHECK_FLOAT(SPARK(&works[1])->fade, 0.0F);
    CHECK_INT(destroys, 1);
    /* and one that gathers, as it's whole */
    SPARK(&works[1])->fade = 1.0F - SPARK_FADE;
    chaos_gather_step(task);
    CHECK_FLOAT(SPARK(&works[1])->fade, 1.0F);
    CHECK_INT(destroys, 2);
    CHECK_INT(chaos_spark_count, 0);
}

TEST(a_spark_gathers)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    struct task *task = &tasks[0];
    NJS_VECTOR *speed;
    int i;

    setup();
    chaos_effect_gather(&pos, 1);
    CHECK_INT(made, 1);
    task->step(task); /* no turns: 8 out along z */
    CHECK_PTR(task->step, chaos_gather_step);
    check_point(&works[0].pos, 10.0F, 20.0F, 38.0F);
    CHECK_FLOAT(works[0].scl.x, 0.1F);
    for (i = 1; destroys == 0; i++) {
        CHECK(i < 25);
        task->step(task);
        CHECK_NEAR(works[0].pos.z, 38.0F - (0.4F * (Float)i), 0.01F);
        CHECK_NEAR(works[0].scl.x, 0.1F + (0.0025F * (Float)i), 0.0001F);
    }
    CHECK(i == 21 || i == 22);
    CHECK_INT(chaos_spark_count, i - 2);
    /* each angle not 0 draws a second one to turn by */
    setup();
    chaos_effect_gather(&pos, 1);
    random_count = 3;
    randoms[0] = 1;
    randoms[1] = 0x6000; /* 270 about x */
    randoms[2] = 0;
    task->step(task);
    speed = task->extra;
    check_point(speed, 0.0F, 0.4F, 0.0F);
    CHECK_INT(_stack_size_, 1);
    /* the y turn moves z to x first, which the x turn leaves */
    random_next = 0;
    random_count = 4;
    randoms[2] = 1;
    randoms[3] = 0x2000; /* 90 about y */
    chaos_effect_gather(&pos, 1);
    tasks[1].step(&tasks[1]);
    check_point(&works[1].pos, 18.0F, 20.0F, 30.0F);
    blocks_left = 0;
    chaos_effect_gather(&pos, 1);
    tasks[2].step(&tasks[2]);
    CHECK_INT(destroys, 1);
}

TEST(how_many_sparks)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};

    setup();
    chaos_effect_gather(&pos, 0);
    CHECK_INT(made, 2);
    check_point(&works[1].pos, 10.0F, 20.0F, 30.0F);
    chaos_effect_gather(&pos, 5);
    CHECK_INT(made, 7);
    chaos_effect_gather(&pos, -1);
    CHECK_INT(made, 7);
    made = TASKS - 1;
    chaos_effect_gather(&pos, 5);
    CHECK_INT(made, TASKS);
}

TEST(a_trails_pieces)
{
    NJS_POINT3 from = {10.0F, 20.0F, 30.0F}, to = {10.0F, 20.0F, 51.5F};
    int i;

    setup();
    chaos_effect_trail(&from, &to, 0); /* 6 pieces of 21.5 / 6 */
    CHECK_INT(made, 8);
    for (i = 0; i < 6; i++) {
        CHECK_PTR(tasks[i].step, chaos_trail_start);
        check_point(&works[i].pos, 10.0F, 20.0F,
                    30.0F + (21.5F / 6.0F * (Float)i));
    }
    CHECK_PTR(tasks[6].step, chaos_spark_step);
    check_point(&works[7].pos, 10.0F, 20.0F, 30.0F);
    to.x = 13.0F;
    to.y = 24.0F;
    to.z = 30.0F; /* 5 off: one piece */
    setup();
    chaos_effect_trail(&from, &to, 3);
    CHECK_INT(made, 4);
    check_point(&works[0].pos, 10.0F, 20.0F, 30.0F);
    to.x = 19.0F;
    to.y = 32.0F; /* 15: 4 pieces */
    setup();
    chaos_effect_trail(&from, &to, 1);
    CHECK_INT(made, 5);
    check_point(&works[3].pos, 16.75F, 29.0F, 30.0F);
    made = TASKS;
    chaos_effect_trail(&from, &to, 1);
    CHECK_INT(made, TASKS);
}

TEST(a_trail_piece_plays_its_frames)
{
    NJS_POINT3 at = {10.0F, 20.0F, 30.0F};
    int i;

    setup();
    chaos_effect_trail(&at, &at, 1);
    works[0].vars.f[0] = 5.0F;
    tasks[0].step(&tasks[0]);
    CHECK_FLOAT(works[0].scl.x, 1.3F);
    CHECK_FLOAT(SPARK(&works[0])->frame, 0.0F);
    CHECK_INT(chaos_trail_count, 0);
    for (i = 1; i <= 7; i++) {
        tasks[0].step(&tasks[0]);
        CHECK_FLOAT(SPARK(&works[0])->frame, 1.25F * (Float)i);
        CHECK_INT(chaos_trail_count, i);
    }
    CHECK_INT(destroys, 0);
    tasks[0].step(&tasks[0]);
    CHECK_INT(destroys, 1);
    CHECK_INT(chaos_trail_count, 7);
}

/* the lists fill once, and one task draws each */
TEST(the_lists_hold_no_more)
{
    int i;

    setup();
    for (i = 0; i < 300; i++) {
        chaos_sparks_add(&works[0]);
    }
    CHECK_INT(chaos_spark_count, 256);
    CHECK_INT(made, 1);
    CHECK_PTR(tasks[0].step, chaos_sparks_draw);
    CHECK_PTR(tasks[0].work, NULL);
    works[TASKS - 1].vars.f[0] = 0.0F;
    tasks[TASKS - 2].work = &works[TASKS - 1];
    for (i = 0; i < 200; i++) {
        SPARK(&works[TASKS - 1])->frame = 0.0F;
        chaos_trail_step(&tasks[TASKS - 2]);
    }
    CHECK_INT(chaos_trail_count, 128);
    CHECK_INT(made, 2);
    CHECK_PTR(tasks[1].step, chaos_trail_draw);
}

TEST(the_sparks_draw)
{
    static const struct {
        Float fade, r, g, b;
    } fades[] = {{0.1F, 0.25F, 0.25F, 0.75F},
                 {0.5F, 0.5F, 0.25F + (0.5F * 25.0F / 255.0F), 0.5F},
                 {0.95F, 0.75F, 0.25F + (25.0F / 255.0F), 0.25F}};
    int i;

    setup();
    camera.ang.y = 0x4000;
    for (i = 0; i < 3; i++) {
        works[i + 50].pos.x = (Float)i;
        works[i + 50].scl.x = 0.5F;
        SPARK(&works[i + 50])->frame = (Float)i + 0.9F;
        SPARK(&works[i + 50])->fade = fades[i].fade;
        chaos_sparks_add(&works[i + 50]);
    }
    chaos_sparks_draw(&tasks[0]);
    CHECK_INT(draws, 3);
    for (i = 0; i < 3; i++) {
        CHECK_PTR(drawn[i].sprite, &chaos_spark_sprite);
        CHECK_INT(drawn[i].frame, i);
        CHECK_INT(drawn[i].attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
        CHECK_INT(drawn[i].source, NJD_COLOR_BLENDING_ONE);
        check_color(&drawn[i].color, 0.5F, fades[i].r, fades[i].g, fades[i].b);
        check_point(&drawn[i].at, (Float)i, 0.0F, 0.0F);
        check_point(&drawn[i].z, 0.5F, 0.0F, 0.0F);
    }
    check_after();
    CHECK_INT(source_now, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(chaos_spark_count, 0);
    CHECK_INT(destroys, 0); /* it lives past the first step */
    chaos_sparks_draw(&tasks[0]);
    CHECK_INT(draws, 3);
}

TEST(the_trail_draws)
{
    setup();
    camera.ang.x = 0x4000;
    works[50].scl.x = 2.0F;
    works[50].pos.y = 7.0F;
    SPARK(&works[50])->frame = 2.0F;
    tasks[50].work = &works[50];
    chaos_trail_step(&tasks[50]);
    CHECK_INT(made, 1); /* the first piece starts the drawer */
    chaos_trail_draw(&tasks[0]);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].sprite, &chaos_trail_sprite);
    CHECK_INT(drawn[0].frame, 3);
    CHECK_INT(drawn[0].attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    check_color(&drawn[0].color, 0.5F, 0.5F, 0.5F, 0.5F);
    check_point(&drawn[0].at, 0.0F, 7.0F, 0.0F);
    check_point(&drawn[0].y, 0.0F, 0.0F, 2.0F);
    check_after();
    CHECK_INT(chaos_trail_count, 0);
    source_now = -1;
    chaos_trail_draw(&tasks[0]);
    CHECK_INT(draws, 1);
    CHECK_INT(source_now, -1); /* nothing to draw sets nothing */
}

/* the drawer lives through a split frame, and ends on its second step */
TEST(a_drawer_ends_on_a_later_step)
{
    int later;

    for (later = 0; later <= 1; later++) {
        setup();
        chaos_sparks_add(&works[50]);
        chaos_sparks_draw(&tasks[0]);
        chaos_sparks_add(&works[50]);
        CHECK_INT(made, 1);
        CHECK_PTR(tasks[0].destructor, chaos_drawer_destroy);
        frame_step = 1;
        frame_later_draws = later;
        chaos_sparks_draw(&tasks[0]);
        CHECK_INT(draws, 1 + later);
        CHECK_INT(destroys, 1);
        CHECK_INT(tasks[0].destructor != NULL, later);
        CHECK_PTR(chaos_spark_drawer, NULL);
        CHECK_INT(chaos_spark_count, 0);
        chaos_sparks_add(&works[50]);
        CHECK_INT(made, 2);
        chaos_trail_drawer = &tasks[1];
        chaos_drawer_destroy(&tasks[0]);
        CHECK_PTR(chaos_trail_drawer, &tasks[1]);
        chaos_drawer_destroy(&tasks[1]);
        CHECK_PTR(chaos_trail_drawer, NULL);
        CHECK_PTR(chaos_spark_drawer, NULL);
        made = TASKS;
        chaos_sparks_add(&works[50]);
        chaos_spark_count = 0;
        chaos_sparks_add(&works[50]);
        CHECK_PTR(chaos_spark_drawer, NULL);
    }
}

TEST(a_splash_of_drops)
{
    struct task_work at;

    setup();
    memset(&at, 0, sizeof at);
    at.pos.x = 1.0F;
    at.pos.y = 2.0F;
    at.pos.z = 3.0F;
    chaos_effect_splash(&at, 0, 5.0F, 10.0F);
    CHECK_INT(made, 0);
    chaos_effect_splash(&at, 3, 5.0F, 10.0F);
    CHECK_INT(made, 3);
    check_point(&works[2].pos, 1.0F, 12.0F, 3.0F);
    CHECK_FLOAT(works[2].scl.z, 5.0F);
    made = TASKS;
    chaos_effect_splash(&at, 3, 5.0F, 10.0F);
}

TEST(a_drop_flies)
{
    struct task_work at;
    int i;

    setup();
    memset(&at, 0, sizeof at);
    chaos_effect_splash(&at, 1, 5.0F, 10.0F);
    random_count = 4;
    randoms[0] = 0x2000; /* along z */
    randoms[1] = HALF; /* a speed of 0.8 */
    randoms[2] = HALF;
    randoms[3] = 0;
    tasks[0].step(&tasks[0]);
    check_point(&works[0].pos, 0.0F, 10.0F, 4.0F);
    CHECK_NEAR(motions[0].speed.x, 0.0F, 0.0001F);
    CHECK_NEAR(motions[0].speed.z, 0.16F, 0.0001F);
    CHECK_NEAR(motions[0].accel.y, 0.48F, 0.0001F);
    CHECK_NEAR(works[0].scl.z, 0.6F, 0.0001F);
    CHECK_INT(DROP(&works[0])->steps, 0);
    CHECK_INT(DROP(&works[0])->limit, 35);
    CHECK_INT(draws, 1);
    for (i = 1; i <= 35; i++) {
        Float turn = njCos(i * 0x1000), squash;

        squash = ((turn < 0.0F ? -turn : turn) + 1.0F) * 0.5F;
        tasks[0].step(&tasks[0]);
        CHECK_NEAR(works[0].scl.x, 0.6F * squash, 0.001F);
        CHECK_NEAR(works[0].scl.y, 0.6F * (1.5F - squash), 0.001F);
        CHECK_NEAR(works[0].pos.z, 4.0F + (0.16F * (Float)i), 0.01F);
        CHECK_NEAR(works[0].pos.y,
                   10.0F + (0.48F * (Float)i) -
                       (0.0272222F * (Float)(i * (i - 1) / 2)),
                   0.01F);
        CHECK_INT(draws, i + 1);
    }
    CHECK_PTR(drawn[4].sprite, &chaos_drop_sprite);
    CHECK_INT(drawn[4].frame, 0);
    check_color(&drawn[4].color, 0.75F, 0.5F, 0.5F, 0.5F);
    CHECK_INT(drawn[4].source, NJD_COLOR_BLENDING_ONE);
    CHECK_INT(drawn[4].attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    check_point(&drawn[4].x, 0.3F, 0.0F, 0.0F); /* a quarter turn on */
    check_point(&drawn[4].y, 0.0F, 0.6F, 0.0F);
    check_after();
    CHECK_INT(destroys, 0);
    tasks[0].step(&tasks[0]);
    CHECK_INT(destroys, 1);
    CHECK_INT(draws, 36);
}

TEST(a_drop_starts_between_the_axes)
{
    struct task_work at;

    setup();
    memset(&at, 0, sizeof at);
    at.pos.x = 100.0F;
    chaos_effect_splash(&at, 1, 5.0F, 10.0F);
    random_count = 4;
    randoms[0] = 0x1000;
    randoms[1] = HALF;
    randoms[2] = HALF;
    randoms[3] = 0;
    njPushMatrix(NULL);
    tasks[0].step(&tasks[0]);
    CHECK_INT(_stack_size_, 2);
    check_point(&works[0].pos, 102.8284F, 10.0F, 2.8284F);
    CHECK_NEAR(motions[0].speed.x, 0.11314F, 0.0001F);
    CHECK_NEAR(motions[0].speed.z, 0.11314F, 0.0001F);
}

TEST(a_drop_draws_by_the_camera)
{
    struct task_work at;

    setup();
    memset(&at, 0, sizeof at);
    chaos_effect_splash(&at, 1, 12.5F, 10.0F);
    works[0].mode = EFFECT_RUN;
    DROP(&works[0])->limit = 100;
    camera.ang.x = camera.ang.y = 0x4000;
    works[0].ang.x = 0x4000 - 0x1000;
    tasks[0].step(&tasks[0]);
    check_point(&drawn[0].x, 0.0F, 0.0F, -6.25F);
    check_point(&drawn[0].y, 12.5F, 0.0F, 0.0F);
    check_point(&drawn[0].z, 0.0F, -6.25F, 0.0F);
    frame_step = 1;
    tasks[0].step(&tasks[0]);
    CHECK_INT(draws, 1);
}

TEST(a_spot_fades)
{
    static struct task spot;
    static struct task_work work;
    int i;

    setup();
    memset(&work, 0, sizeof work);
    spot.work = &work;
    boss.pos.x = 1.0F;
    boss.pos.y = 2.0F;
    boss.pos.z = 3.0F;
    SPOT(&work)->alpha = 0.6F;
    chaos_spot_step(&spot);
    check_point(&work.pos, 1.0F, 2.1F, 3.0F);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].sprite, &chaos_spot_sprite);
    CHECK_INT(drawn[0].attr, NJD_SPRITE_ALPHA);
    CHECK_INT(drawn[0].frame, 0);
    CHECK_INT(drawn[0].source, NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(drawn[0].destination, NJD_COLOR_BLENDING_INVSRCALPHA);
    check_color(&drawn[0].color, 0.6F, 0.0F, 0.0F, 0.0F);
    check_point(&drawn[0].at, 1.0F, 2.7F, 3.0F);
    check_point(&drawn[0].x, 0.625F, 0.0F, 0.0F);
    check_point(&drawn[0].y, 0.0F, 0.0F, 0.625F); /* flat */
    check_after();
    boss.pos.x = 99.0F;
    for (i = 1; destroys == 0; i++) {
        chaos_spot_step(&spot);
        CHECK(i < 100);
    }
    CHECK(i == 91 || i == 92);
    check_point(&work.pos, 1.0F, 2.1F, 3.0F);
    CHECK_INT(draws, i - 1);
    check_color(&drawn[60].color, 0.2F, 0.0F, 0.0F, 0.0F);
    check_point(&drawn[60].x, 0.25F, 0.0F, 0.0F);
    SPOT(&work)->alpha = 0.5F;
    frame_step = 1;
    draws = 0;
    chaos_spot_step(&spot);
    CHECK_INT(draws, 0);
    frame_later_draws = TRUE;
    chaos_spot_step(&spot);
    CHECK_INT(draws, 1);
    destroys = 0;
    SPOT(&work)->alpha = 0.1F / 15.0F; /* to 0 on the dot */
    chaos_spot_step(&spot);
    CHECK_FLOAT(SPOT(&work)->alpha, 0.0F);
    CHECK_INT(destroys, 1);
    CHECK_INT(draws, 1);
}

/* the light */
static struct {
    Int type;
    Float r, g, b, spc, dif, amb, near, far, x, y, z;
    Bool on;
    int resets, deletes;
} light;

void njCreateLight(NJS_LIGHT *l, Int type)
{
    CHECK_PTR(l, &chaos_light);
    light.type = type;
}

void njDeleteLight(NJS_LIGHT *l)
{
    CHECK_PTR(l, &chaos_light);
    light.deletes++;
}

void njSetLightColor(NJS_LIGHT *l, Float r, Float g, Float b)
{
    light.r = r;
    light.g = g;
    light.b = b;
}

void njSetLightIntensity(NJS_LIGHT *l, Float spc, Float dif, Float amb)
{
    light.spc = spc;
    light.dif = dif;
    light.amb = amb;
}

void njSetLightRange(NJS_LIGHT *l, Float nrang, Float frang)
{
    light.near = nrang;
    light.far = frang;
}

void njLightOn(NJS_LIGHT *l)
{
    light.on = TRUE;
}

void njUnitLightMatrix(NJS_LIGHT *l)
{
    light.resets++;
}

void njTranslateLight(NJS_LIGHT *l, Float x, Float y, Float z)
{
    light.x = x;
    light.y = y;
    light.z = z;
}

void njTranslateLightV(NJS_LIGHT *l, NJS_VECTOR *v)
{
    njTranslateLight(l, v->x, v->y, v->z);
}

TEST(the_cyan_light)
{
    struct task_work at;

    setup();
    memset(&at, 0, sizeof at);
    chaos_light_create(30.0F);
    CHECK_INT(light.type, NJD_POINT_LIGHT);
    CHECK_INT(light.on, TRUE);
    CHECK_FLOAT(light.r, 0.0F);
    CHECK_FLOAT(light.g, 1.0F);
    CHECK_FLOAT(light.b, 1.0F);
    CHECK_FLOAT(light.spc, 0.5F);
    CHECK_FLOAT(light.dif, 1.0F);
    CHECK_FLOAT(light.amb, 1.0F);
    CHECK_FLOAT(light.near, 30.0F);
    CHECK_FLOAT(light.far, 30.0F);
    at.pos.x = 1.0F;
    at.pos.y = 2.0F;
    at.pos.z = 3.0F;
    chaos_light_follow(&at);
    CHECK_FLOAT(light.x, 1.0F);
    CHECK_FLOAT(light.y, 2.0F);
    CHECK_FLOAT(light.z, 3.0F);
    chaos_light_place(&at.pos, 5.0F);
    CHECK_FLOAT(light.x, 1.0F);
    CHECK_FLOAT(light.y, 7.0F);
    CHECK_FLOAT(light.z, 3.0F);
    CHECK_INT(light.resets, 2);
    chaos_light_delete();
    CHECK_INT(light.deletes, 1);
}

TEST(a_pulse)
{
    static NJS_OBJECT object;
    int i;

    setup();
    object.evalflags = 0xffffffff;
    chaos_effect_pulse(&object, NULL);
    CHECK_INT(object.evalflags, ~(Uint32)NJD_EVAL_UNIT_SCL);
    for (i = 1; i <= 64; i++) {
        Float sine = njSin(i * 0x400);

        tasks[0].step(&tasks[0]);
        CHECK_NEAR(object.scl[0], 0.85F + (0.3F * (sine < 0.0F ? -sine : sine)),
                   0.001F);
        CHECK_INT(works[0].ang.x, i * 0x400);
        CHECK_FLOAT(object.scl[1], object.scl[0]);
        CHECK_FLOAT(object.scl[2], object.scl[0]);
    }
    CHECK_INT(destroys, 0);
    object.evalflags = 0xffffffff;
    made = TASKS;
    chaos_effect_pulse(&object, NULL);
    CHECK_INT(object.evalflags, 0xffffffff);
}

TEST(a_fade_of_materials)
{
    static NJS_MATERIAL a[3], b[1];
    static NJS_MODEL models[2];
    static NJS_OBJECT objects[2];
    NJS_OBJECT *list[3] = {&objects[0], &objects[1], NULL};
    struct task *task;
    int i;

    setup();
    models[0].mats = a;
    models[0].nbMat = 2;
    models[1].mats = b;
    models[1].nbMat = 1;
    objects[0].model = &models[0];
    objects[1].model = &models[1];
    a[0].attrflags = 1;
    chaos_set_alpha(list, 0.5F);
    CHECK_INT(a[0].attrflags, 1 | NJD_FLAG_USE_ALPHA);
    CHECK_INT(a[1].diffuse.argb.a, 127);
    CHECK_INT(b[0].diffuse.argb.a, 127);
    CHECK_INT(b[0].attrflags, NJD_FLAG_USE_ALPHA);
    CHECK_INT(a[2].attrflags, 0);
    chaos_set_alpha(list, 1.0F);
    CHECK_INT(a[0].diffuse.argb.a, 255);
    task = chaos_fade_alpha(&tasks[TASKS - 1], list, 0.2F, 1.0F, 4);
    CHECK_INT(a[0].diffuse.argb.a, 51);
    CHECK_PTR(task->work, NULL);
    for (i = 1; i <= 3; i++) {
        CHECK_PTR(task->step, chaos_fade_step);
        task->step(task);
        CHECK_INT(a[0].diffuse.argb.a, (int)((0.2F + (0.2F * i)) * 255.0F));
    }
    task->step(task);
    CHECK_INT(b[0].diffuse.argb.a, 255);
    CHECK_PTR(task->step, task_destroy);
    made = TASKS;
    CHECK_PTR(chaos_fade_alpha(&tasks[TASKS - 1], list, 0.0F, 1.0F, 4), NULL);
    CHECK_INT(b[0].diffuse.argb.a, 255);
}
