/* src/player/knuckles_effects.c: his punches, digging, radar and heat */
#include <math.h>
#include <stdlib.h>

static int randoms[4];
static int random_next;

static int test_rand(void)
{
    return randoms[random_next++ % 4];
}

#include "check.h"
#include "fakes/xmtrx.h"

#define rand test_rand
#include "player/knuckles_effects.c"
#undef rand

#define UNIT (RAND_MAX + 1)

static NJS_MATRIX stack[8];
static struct task tasks[64], *killed;
static union {
    struct effect_work effect;
    struct fountain_work fountain;
    struct mote_work mote;
    struct pulse_work pulse;
    char room[256];
} works[64];
static struct task_work player, camera;
static struct collision_work collision;
static struct collision_shape shape;
static int made, room, kills, leaves;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 6);
    if (made >= room) {
        return NULL;
    }
    tasks[made].work = (void *)&works[made];
    tasks[made].step = step;
    return &tasks[made++];
}

void task_kill(struct task *of)
{
    killed = of;
    kills++;
}

void collision_init(struct task *of, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_PTR(shapes, wave_shapes);
    CHECK_INT(kind, COLLISION_OBJECT);
    CHECK_INT(count, 1);
    collision.shapes = &shape;
    EFFECT(of)->collision = &collision;
}

Bool placement_try_leave(struct task *of)
{
    leaves++;
    return FALSE;
}

static int rings, scatters;
static NJS_POINT3 rings_at;

void ring_scatter(Float x, Float y, Float z, int count)
{
    rings_at.x = x;
    rings_at.y = y;
    rings_at.z = z;
    rings += count;
    scatters++;
}

/* the drawing: what the last draw saw */
static struct seen {
    void *what;
    int n;
    Uint32 attr;
    NJS_MATRIX m;
    Float alpha, pri;
    int source, destination;
} seen;
static int draws;
static Float alpha;
static int source, destination;

void draw_set_material(Float a, Float r, Float g, Float b)
{
    alpha = a;
    CHECK_FLOAT(g, r);
    CHECK_FLOAT(b, r);
}

void njColorBlendingMode(Int target, Int mode)
{
    if (target == NJD_SOURCE_COLOR) {
        source = mode;
    } else {
        destination = mode;
    }
}

static void see(void *what, int n, Uint32 attr)
{
    seen.what = what;
    seen.n = n;
    seen.attr = attr;
    seen.alpha = alpha;
    seen.source = source;
    seen.destination = destination;
    njGetMatrix(&seen.m);
    draws++;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    see(sp, n, attr);
}

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    see(sp, n, attr);
    seen.pri = pri;
}

void draw_tree(NJS_OBJECT *object)
{
    see(object, 0, 0);
}

static struct {
    NJS_POINT3 points[STRIP_POINTS];
    NJS_COLOR colors[STRIP_POINTS];
} strips[TRAIL_RINGS];
static int strip_count;

void njDrawTriangle3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    int i;

    CHECK_PTR(p, &trail_strip);
    CHECK_INT(n, 16);
    CHECK_INT(attr, NJD_TRANSPARENT | NJD_FILL | NJD_DRAW_CONNECTED);
    CHECK_INT(source, NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(destination, NJD_COLOR_BLENDING_ONE);
    for (i = 0; i < STRIP_POINTS; i++) {
        strips[strip_count].points[i] = trail_points[i];
        strips[strip_count].colors[i] = trail_colors[i];
    }
    strip_count++;
}

static NJS_POINT3 start = {10.0F, 20.0F, 30.0F};

static void setup(void)
{
    int i;

    njInitMatrix(stack, 8, 0);
    room = 64;
    player_work[0] = &player;
    player.collision = &collision;
    collision.shapes = &shape;
    camera_work = &camera;
    for (i = 0; i < 4; i++) {
        randoms[i] = UNIT / 2;
    }
}

/* a task of step's own, at start */
static struct effect_work *effect(void (*step)(struct task *of))
{
    setup();
    task_create(TASK_WORK, 6, step);
    works[0].effect.pos = start;
    return &works[0].effect;
}

static void run(int steps)
{
    while (steps-- > 0) {
        tasks[0].step(&tasks[0]);
    }
}

/* the last draw drew what, at x, y, z */
static void saw(void *what, Float x, Float y, Float z)
{
    CHECK_PTR(seen.what, what);
    CHECK_NEAR(seen.m[12], x, 0.001F);
    CHECK_NEAR(seen.m[13], y, 0.001F);
    CHECK_NEAR(seen.m[14], z, 0.001F);
    CHECK_INT(_stack_size_, 1);
    /* the material is put back */
    CHECK_FLOAT(alpha, 0.0F);
}

/* step 1 of a frame draws only where frame_later_draws says */
static void draws_by_the_frame(void)
{
    int drew = draws;

    frame_step = 1;
    run(1);
    CHECK_INT(draws, drew);
    frame_later_draws = TRUE;
    run(1);
    CHECK_INT(draws, drew + 1);
    frame_step = 2;
    run(1);
    CHECK_INT(draws, drew + 1);
    frame_step = 0;
    frame_later_draws = FALSE;
}

TEST(a_fists_flash_plays_six_frames)
{
    struct effect_work *work = effect(knuckles_fist_flash_step);
    int i;

    work->scale = 9.0F;
    for (i = 0; i < 12; i++) {
        run(1);
        saw(&flash_sprite, 10.0F, 20.0F, 30.0F);
        CHECK_INT(seen.n, i / 2);
        CHECK_FLOAT(seen.alpha, 0.5F);
        CHECK_INT(seen.source, NJD_COLOR_BLENDING_SRCALPHA);
        CHECK_INT(seen.destination, NJD_COLOR_BLENDING_ONE);
        CHECK_INT(seen.attr,
                  NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE | NJD_SPRITE_COLOR);
        CHECK_INT(leaves, i + 1);
    }
    CHECK_INT(kills, 0);
    run(1);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 12);
    CHECK_INT(leaves, 12);
#ifdef SA_US
    CHECK(tasks[0].draw == knuckles_fist_flash_draw);
#endif
}

TEST(a_flash_draws_on_the_steps_that_draw)
{
    effect(knuckles_fist_flash_step);
    draws_by_the_frame();
}

TEST(a_punchs_wave_moves_and_shrinks)
{
    struct effect_work *work = effect(knuckles_punch_wave_step);
    int i;

    work->speed.x = 1.0F;
    work->speed.y = 2.0F;
    work->speed.z = 3.0F;
    run(1);
    saw(&wave_sprite, 10.0F, 20.0F, 30.0F);
    CHECK_FLOAT(seen.alpha, 0.8F);
    CHECK_INT(stub_calls("collision_register"), 0);
    run(3);
    saw(&wave_sprite, 13.0F, 26.0F, 39.0F);
    CHECK_NEAR(work->scale, 0.75F, 0.001F);
    CHECK_NEAR(shape.radius, 6.0F, 0.001F);
    CHECK_NEAR(seen.alpha, 0.6F, 0.001F);
    CHECK_INT(stub_calls("collision_register"), 3);
    CHECK_INT(leaves, 4);
    for (i = 0; kills == 0; i++) {
        CHECK(i < 10);
        run(1);
    }
    /* 12 twelfths, give or take the rounding */
    CHECK_NEAR(i, 9, 1);
    CHECK_INT(stub_calls("collision_register"), i + 2);
}

TEST(a_wave_draws_on_the_steps_that_draw)
{
    effect(knuckles_punch_wave_step);
    draws_by_the_frame();
}

TEST(a_puff_drifts_a_random_way_slowing)
{
    struct effect_work *work = effect(knuckles_puff_step);

    randoms[0] = UNIT / 2;
    randoms[1] = 0;
    randoms[2] = UNIT / 2;
    camera.ang.y = 0x4000;
    run(1);
    CHECK_NEAR(work->speed.x, 0.0F, 0.001F);
    CHECK_NEAR(work->speed.y, -0.5F, 0.001F);
    CHECK_NEAR(work->speed.z, 0.0F, 0.001F);
    saw(&puff_sprite, 10.0F, 20.0F, 30.0F);
    CHECK_NEAR(seen.alpha, 0.02F, 0.0001F);
    CHECK_INT(seen.attr,
              NJD_SPRITE_ALPHA | NJD_SPRITE_VFLIP | NJD_SPRITE_COLOR);
    /* it faces the camera, at size 3 */
    CHECK_NEAR(seen.m[2], -3.0F, 0.001F);
    CHECK_NEAR(seen.m[5], 3.0F, 0.001F);
    run(1);
    CHECK_NEAR(work->pos.y, 19.5F, 0.001F);
    CHECK_NEAR(work->speed.y, -0.4875F, 0.0001F);
    run(74);
    CHECK_NEAR(work->scale, 0.5F, 0.001F);
    CHECK_NEAR(seen.alpha, 0.0125F, 0.0001F);
    CHECK_NEAR(seen.m[5], 3.5F, 0.001F);
    run(70);
    CHECK_INT(kills, 0);
    run(6);
    CHECK(kills > 0);
}

TEST(a_puff_with_no_way_goes_along_x)
{
    struct effect_work *work = effect(knuckles_puff_step);

    run(1);
    CHECK_FLOAT(work->speed.x, 0.5F);
    CHECK_FLOAT(work->speed.y, 0.0F);
    CHECK_FLOAT(work->speed.z, 0.0F);
    frame_step = 1;
    frame_later_draws = TRUE;
    run(1);
    CHECK_INT(draws, 1);
}

TEST(a_burst_flings_ten_glows)
{
    setup();
    randoms[0] = 0;
    randoms[1] = UNIT / 4;
    randoms[2] = UNIT / 2;
    randoms[3] = UNIT / 4 * 3;
    knuckles_make_burst(&start, 0);
    CHECK_INT(made, 10);
    CHECK(tasks[9].step == burst_step);
    CHECK_FLOAT(works[9].effect.pos.z, 30.0F);
    CHECK_NEAR(works[0].effect.speed.x, 2.0F, 0.001F);
    CHECK_NEAR(works[0].effect.speed.y, 1.0F, 0.001F);
    CHECK_NEAR(works[0].effect.speed.z, 0.0F, 0.001F);
    CHECK_NEAR(works[1].effect.speed.x, -1.0F, 0.001F);
    made = 0;
    room = 3;
    knuckles_make_burst(&start, 0);
    CHECK_INT(made, 3);
}

TEST(a_glow_slows_and_fades_over_30_steps)
{
    struct effect_work *work = effect(burst_step);

    work->speed.x = 1.0F;
    work->speed.y = -0.1F;
    run(1);
    CHECK_INT(work->mode, EFFECT_PLAY);
    CHECK_NEAR(work->speed.x, 0.95F, 0.0001F);
    CHECK_NEAR(work->speed.y, -0.1F, 0.0001F);
    CHECK_NEAR(work->pos.x, 10.95F, 0.0001F);
#ifdef SA_US
    burst_draw(&tasks[0]);
#endif
    saw(&puff_sprite, 10.95F, 19.9F, 30.0F);
    CHECK_NEAR(seen.alpha, 29.0F / 30.0F, 0.001F);
    run(29);
    CHECK_INT(kills, 0);
    CHECK_NEAR(seen.alpha, 0.0F, 0.001F);
    run(1);
    CHECK_INT(kills, 1);
    CHECK_INT(leaves, 30);
}

TEST(a_glow_drags_by_its_way_and_never_by_little)
{
    struct effect_work *work = effect(burst_step);

    /* still but for the drag's own 0.1 down, it is dragged along x */
    work->speed.y = -0.1F;
    run(1);
    CHECK_NEAR(work->speed.x, -0.05F, 0.0001F);
    CHECK_NEAR(work->speed.y, -0.1F, 0.0001F);
    work->speed.x = 0.01F;
    work->speed.y = 0.9F;
    work->speed.z = -0.01F;
    run(1);
    /* a drag under a thousandth is none */
    CHECK_FLOAT(work->speed.x, 0.01F);
    CHECK_NEAR(work->speed.y, 0.85F, 0.0001F);
    CHECK_FLOAT(work->speed.z, -0.01F);
    work->speed.y = -0.09F;
    work->speed.z = -1.0F;
    run(1);
    CHECK_FLOAT(work->speed.y, -0.09F);
    CHECK_NEAR(work->speed.z, -0.95F, 0.0001F);
    draws_by_the_frame();
}

TEST(dirt_falls_below_its_floor_and_sinks)
{
    struct effect_work *work = effect(knuckles_dirt_step);

    randoms[0] = UNIT / 4;
    randoms[1] = UNIT / 2;
    randoms[2] = UNIT / 4;
    work->speed.x = 1.0F;
    work->speed.y = 0.4F;
    work->speed.z = 2.0F;
    run(1);
    CHECK_INT(draws, 0);
    CHECK_NEAR(work->floor, 19.75F, 0.001F);
    CHECK_NEAR(work->scale, 1.5F, 0.001F);
    CHECK_FLOAT(work->flip, 1.0F);
    run(1);
    /* stretched by its speed up, 0.2 */
    saw(&dirt_sprite, 11.0F, 20.2F, 32.0F);
    CHECK_NEAR(seen.m[0], 0.95F * 1.5F, 0.001F);
    CHECK_NEAR(seen.m[5], -1.05F * 1.5F, 0.001F);
    CHECK_INT(seen.destination, NJD_COLOR_BLENDING_INVSRCALPHA);
    CHECK_INT(seen.attr, NJD_SPRITE_ALPHA);
    run(3);
    CHECK_INT(work->mode, EFFECT_SINK);
    CHECK_NEAR(work->pos.y, 19.6F, 0.001F);
    run(1);
    CHECK_NEAR(work->pos.y, 19.4F, 0.001F);
    CHECK_FLOAT(work->pos.x, 14.0F);
    run(42);
    CHECK_INT(kills, 0);
    CHECK_INT(leaves, 47);
    run(1);
    CHECK_INT(kills, 1);
}

TEST(dirt_stretches_a_quarter_at_most)
{
    struct effect_work *work = effect(knuckles_dirt_step);

    randoms[2] = UNIT / 2;
    run(1);
    CHECK_FLOAT(work->flip, -1.0F);
    work->scale = 1.0F;
    work->speed.y = 2.2F;
    run(1);
    CHECK_NEAR(seen.m[0], -0.75F, 0.001F);
    CHECK_NEAR(seen.m[5], -1.25F, 0.001F);
    work->speed.y = -3.0F;
    run(1);
    CHECK_NEAR(seen.m[0], -1.25F, 0.001F);
    CHECK_NEAR(seen.m[5], -0.75F, 0.001F);
    camera.ang.y = 0x4000;
    run(1);
    CHECK_NEAR(seen.m[2], 1.25F, 0.001F);
    camera.ang.y = 0;
    camera.ang.x = 0x4000;
    run(1);
    CHECK_NEAR(seen.m[6], -0.75F, 0.001F);
    draws_by_the_frame();
}

TEST(the_radars_sprite_sits_nearer_when_smaller)
{
    setup();
    knuckles_draw_radar_sprite(&start, 3, 2.0F, 0.6F);
    CHECK_PTR(seen.what, &radar_sprite);
    CHECK_INT(seen.n, 3);
    CHECK_FLOAT(seen.alpha, 0.6F);
    CHECK_NEAR(seen.pri, -1.98F, 0.0001F);
    CHECK_INT(seen.attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    CHECK_INT(seen.source, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_FLOAT(radar_sprite.p.x, 10.0F);
    CHECK_FLOAT(radar_sprite.p.y, 20.0F);
    CHECK_FLOAT(radar_sprite.sx, 2.0F);
    CHECK_FLOAT(radar_sprite.sy, 2.0F);
    CHECK_FLOAT(alpha, 0.0F);
    frame_step = 1;
    knuckles_draw_radar_sprite(&start, 3, 2.0F, 0.6F);
    CHECK_INT(draws, 1);
    frame_later_draws = TRUE;
    knuckles_draw_radar_sprite(&start, 3, 2.0F, 0.6F);
    CHECK_INT(draws, 2);
}

TEST(rocks_scatter_four_ways_about_a_speed)
{
    NJS_VECTOR speed = {1.0F, 2.0F, 3.0F};

    setup();
    randoms[0] = 0;
    randoms[1] = UNIT / 4 * 3;
    randoms[2] = UNIT / 2;
    randoms[3] = UNIT / 4;
    knuckles_scatter_rocks(&start, &speed);
    CHECK_INT(made, 4);
    CHECK(tasks[3].step == rock_step);
    CHECK_FLOAT(works[0].effect.pos.y, 20.0F);
    CHECK_NEAR(works[0].effect.speed.x, 1.5F, 0.001F);
    CHECK_NEAR(works[0].effect.speed.y, 1.75F, 0.001F);
    CHECK_NEAR(works[0].effect.speed.z, 3.0F, 0.001F);
    CHECK_NEAR(works[0].effect.ang_x, 0x4000, 4);
    CHECK_NEAR(works[0].effect.spin, 2048, 1);
    CHECK_NEAR(works[0].effect.ang_z, 0xc000, 4);
    made = 0;
    room = 1;
    knuckles_scatter_rocks(&start, &speed);
    CHECK_INT(made, 1);
}

TEST(a_rock_tumbles_down_for_60_steps)
{
    struct effect_work *work = effect(rock_step);

    work->speed.x = 1.0F;
    work->speed.z = -1.0F;
    work->spin = 0x2000;
    run(2);
    CHECK_NEAR(work->speed.y, -0.2F, 0.001F);
    saw(&rock_sprite, 12.0F, 19.7F, 28.0F);
    CHECK_INT(work->ang_x, 0x4000);
    CHECK_INT(work->ang_z, 0x4000);
    /* z turns x to y, and then x turns y to z */
    CHECK_NEAR(seen.m[2], 1.0F, 0.001F);
    CHECK_INT(seen.attr, NJD_SPRITE_ALPHA);
    run(28);
    CHECK_FLOAT(work->speed.y, -2.0F);
    run(29);
    CHECK_INT(kills, 0);
    run(1);
    CHECK_INT(kills, 1);
    work->timer = 0;
    draws_by_the_frame();
}

TEST(a_fountain_throws_32_rings_a_few_at_a_time)
{
    int i;

    setup();
    knuckles_make_fountain(&start);
    CHECK_INT(made, 1);
    /* 5.1 at most, cut down to a whole ring */
    for (i = 0; i < 4; i++) {
        randoms[i] = RAND_MAX;
    }
    room = 1;
    run(1);
    CHECK_INT(works[0].fountain.rings, 32);
    run(16);
    CHECK_INT(scatters, 0);
    run(1);
    CHECK_INT(rings, 5);
    CHECK_FLOAT(rings_at.x, 10.0F);
    CHECK_FLOAT(rings_at.y, 12.0F);
    CHECK_FLOAT(rings_at.z, 30.0F);
    run(17 * 5);
    CHECK_INT(rings, 30);
    CHECK_INT(kills, 0);
    run(17);
    CHECK_INT(rings, 32);
    CHECK_INT(kills, 1);
    room = 1;
    knuckles_make_fountain(&start);
    CHECK_INT(made, 1);
}

TEST(a_fountain_throws_dirt_round_every_eighth_step)
{
    int i;

    setup();
    knuckles_make_fountain(&start);
    run(7);
    CHECK_INT(made, 1);
    run(1);
    /* 32 ways of dirt from a random start, and 4 rocks */
    CHECK_INT(made, 37);
    for (i = 0; i < 32; i++) {
        Angle ang = 0x400 + (i * 0x800);

        CHECK(tasks[1 + i].step == knuckles_dirt_step);
        CHECK_FLOAT(works[1 + i].effect.pos.x, 10.0F);
        CHECK_NEAR(works[1 + i].effect.speed.x, njSin(ang) * 0.5F, 0.001F);
        CHECK_NEAR(works[1 + i].effect.speed.y, 1.125F, 0.001F);
        CHECK_NEAR(works[1 + i].effect.speed.z, njCos(ang) * 0.5F, 0.001F);
    }
    CHECK(tasks[33].step == rock_step);
    CHECK_NEAR(works[33].effect.speed.y, 1.0F, 0.001F);
    CHECK_NEAR(works[33].effect.speed.x, 0.0F, 0.001F);
    made = room;
    run(8);
    CHECK_INT(made, room);
}

TEST(a_mote_circles_him_and_leaves_copies)
{
    setup();
    player.pos.x = 100.0F;
    player.pos.y = 50.0F;
    randoms[0] = UNIT / 2; /* the way round */
    randoms[1] = UNIT / 4; /* height */
    randoms[2] = UNIT / 5 * 3; /* radius */
    randoms[3] = 0; /* angle */
    knuckles_make_mote(0.5F);
    CHECK_NEAR(works[0].mote.height, 3.0F, 0.001F);
    CHECK_NEAR(works[0].mote.radius, 4.0F, 0.001F);
    CHECK_INT(works[0].mote.turn, 2064);
    CHECK_FLOAT(works[0].mote.alpha, 0.5F);
    works[0].mote.turn = 0x4000;
    run(1);
    saw(&mote_sprite, 100.0F, 53.0F, 4.0F);
    CHECK_NEAR(seen.alpha, 0.5F * 17.0F / 18.0F, 0.0001F);
    CHECK_INT(made, 2);
    CHECK(tasks[1].step == mote_trail_step);
    CHECK_NEAR(works[1].mote.alpha, 0.5F * 17.0F / 18.0F, 0.0001F);
    CHECK_NEAR(works[1].mote.pos.z, 4.0F, 0.001F);
    room = 2;
    run(16);
    CHECK_INT(kills, 0);
    CHECK_INT(made, 2);
    run(2);
    CHECK(kills > 0);
    /* the other way round */
    made = 0;
    random_next = 0;
    randoms[0] = 0;
    knuckles_make_mote(0.0F);
    CHECK_INT(works[0].mote.turn, -16);
}

TEST(a_motes_copy_fades_in_6_steps)
{
    int i;

    effect(mote_trail_step);
    works[0].mote.pos = start;
    works[0].mote.alpha = 0.6F;
    run(1);
    saw(&mote_sprite, 10.0F, 20.0F, 30.0F);
    CHECK_NEAR(seen.alpha, 0.5F, 0.001F);
    for (i = 1; kills == 0; i++) {
        CHECK(i < 8);
        run(1);
    }
    CHECK_NEAR(i, 6, 1);
#ifdef SA_US
    works[0].mote.age = 0.5F;
    mote_trail_draw(&tasks[0]);
    CHECK_NEAR(seen.alpha, 0.3F, 0.001F);
#endif
    works[0].mote.age = 0.0F;
    draws_by_the_frame();
}

TEST(motes_and_pulses_need_the_player)
{
    setup();
    knuckles_make_mote(1.0F);
    player_work[0] = NULL;
    run(1);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 0);
    knuckles_make_mote(1.0F);
    CHECK_INT(made, 1);
    made = 0;
    knuckles_pulse_in();
    run(1);
    CHECK_INT(kills, 2);
#ifdef SA_US
    pulse_draw(&tasks[0]);
#endif
    CHECK_INT(draws, 0);
    player_work[0] = &player;
    room = 1;
    knuckles_make_mote(1.0F);
    knuckles_pulse_in();
    knuckles_pulse_out();
    CHECK_INT(made, 1);
}

TEST(his_swing_brightens_to_frame_25)
{
    struct angles ang = {0, 0, 0};

    setup();
    knuckles_draw_swing(&start, &ang, 20.0F);
    saw(&knuckles_swing_object, 10.0F, 20.0F, 30.0F);
    CHECK_FLOAT(seen.alpha, 0.0F);
    CHECK_NEAR(seen.m[0], -1.0F, 0.001F);
    CHECK_NEAR(seen.m[5], 2.0F, 0.001F);
    knuckles_draw_swing(&start, &ang, 22.0F);
    CHECK_NEAR(seen.alpha, 0.3F, 0.001F);
    knuckles_draw_swing(&start, &ang, 25.0F);
    CHECK_NEAR(seen.alpha, 0.75F, 0.001F);
    /* half a turn about x every 5 frames */
    CHECK_NEAR(seen.m[5], -2.0F, 0.01F);
    knuckles_draw_swing(&start, &ang, 30.0F);
    CHECK_FLOAT(seen.alpha, 0.0F);
    ang.y = 0x4000;
    knuckles_draw_swing(&start, &ang, 30.0F);
    CHECK_NEAR(seen.m[2], -1.0F, 0.01F);
    ang.z = 0x4000;
    ang.y = 0;
    knuckles_draw_swing(&start, &ang, 30.0F);
    CHECK_NEAR(seen.m[1], -1.0F, 0.01F);
    ang.z = 0;
    ang.x = 0x4000;
    knuckles_draw_swing(&start, &ang, 30.0F);
    CHECK_NEAR(seen.m[6], 2.0F, 0.01F);
    frame_step = 1;
    frame_later_draws = TRUE;
    knuckles_draw_swing(&start, &ang, 30.0F);
    CHECK_INT(draws, 7);
}

static NJS_MATERIAL aura_material[1];
static NJS_MODEL aura_model;

static void aura(void)
{
    aura_model.mats = aura_material;
    knuckles_aura_object->model = &aura_model;
}

TEST(his_aura_shrinks_and_turns_with_its_pulse)
{
    setup();
    aura();
    knuckles_draw_aura(&start, 0.0F);
    saw(knuckles_aura_object, 10.0F, 20.0F, 30.0F);
    CHECK_NEAR(seen.alpha, 0.0F, 0.0F);
    CHECK_NEAR(seen.m[0], 2.0F, 0.001F);
    CHECK_INT(aura_material[0].attr_texId, 1);
    knuckles_draw_aura(&start, 0.5F);
    CHECK_NEAR(seen.alpha, -0.3F, 0.001F);
    CHECK_NEAR(seen.m[0], 1.75F, 0.001F);
    CHECK_NEAR(seen.m[5], 1.75F, 0.001F);
    knuckles_draw_aura(&start, 0.0625F);
    CHECK_NEAR(seen.m[2], -1.996F, 0.001F);
    frame_step = 1;
    knuckles_draw_aura(&start, 0.0F);
    CHECK_INT(draws, 3);
    frame_later_draws = TRUE;
    knuckles_draw_aura(&start, 0.0F);
    CHECK_INT(draws, 4);
}

static int pulse_steps(void)
{
    int i;

    for (i = 0; kills == 0; i++) {
        CHECK(i < 30);
        run(1);
    }
    return i;
}

TEST(a_pulse_shrinks_onto_him)
{
    setup();
    aura();
    shape.center = start;
    knuckles_pulse_in();
    works[0].pulse.speed = 0.25F;
    run(1);
    CHECK_NEAR(seen.m[0], 4.8F, 0.001F);
    CHECK_NEAR(seen.m[12], 10.0F, 0.001F);
    CHECK_NEAR(seen.m[13], 20.0F, 0.001F);
    CHECK_NEAR(seen.alpha, -0.25F, 0.001F);
    /* its own material names the second texture */
    CHECK_INT(((NJS_OBJECT *)seen.what)->model->mats->attr_texId, 2);
    CHECK_INT(aura_material[0].attr_texId, 0);
    run(2);
    CHECK_NEAR(seen.m[5], 2.4F, 0.001F);
    CHECK_NEAR(seen.alpha, -0.75F, 0.001F);
    run(1);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 3);
    made = kills = 0;
    works[0].pulse.age = 0.0F;
    knuckles_pulse_in();
    CHECK_NEAR(pulse_steps(), 18, 1);
}

TEST(a_pulse_grows_from_him)
{
    setup();
    aura();
    knuckles_pulse_out();
    CHECK_NEAR(pulse_steps(), 24, 1);
    works[0].pulse.age = 0.0F;
    works[0].pulse.speed = 0.5F;
    run(1);
    CHECK_NEAR(seen.m[0], 2.55F, 0.001F);
    CHECK_NEAR(seen.alpha, -0.5F, 0.001F);
    works[0].pulse.speed = 0.0F;
    draws_by_the_frame();
}

TEST(a_trails_ring_goes_round_behind_him)
{
    int i;

    setup();
    player.pos = start;
    knuckles_trail_clear();
    knuckles_trail_draw(&player);
    CHECK_INT(trail.count, 1);
    CHECK_INT(strip_count, 0);
    for (i = 0; i < 8; i++) {
        /* he faces +x: drawn half round, the ring's -7.5 is +7.5 */
        CHECK_NEAR(trail.rings[0].points[i].x, 17.5F, 0.001F);
        CHECK_NEAR(trail.rings[0].points[i].y,
                   27.5F + (5.0F * njSin(i * 0x2000)), 0.001F);
        CHECK_NEAR(trail.rings[0].points[i].z,
                   30.0F - (5.0F * njCos(i * 0x2000)), 0.001F);
    }
    player.pos.x = 0.0F;
    player.ang.y = 0x4000;
    knuckles_trail_draw(&player);
    CHECK_NEAR(trail.rings[1].points[0].x, 17.5F, 0.001F);
    CHECK_NEAR(trail.rings[0].points[0].z, 37.5F, 0.001F);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_strip_joins_each_ring_to_the_next)
{
    int i, j;

    setup();
    for (i = 0; i < 5; i++) {
        player.pos.x = i;
        strip_count = 0;
        knuckles_trail_draw(&player);
    }
    CHECK_INT(trail.count, 5);
    CHECK_INT(strip_count, 4);
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 9; j++) {
            CHECK_NEAR(strips[i].points[j * 2].x, 11.5F - i, 0.001F);
            CHECK_NEAR(strips[i].points[(j * 2) + 1].x, 10.5F - i, 0.001F);
            CHECK_NEAR(strips[i].points[j * 2].y,
                       trail.rings[i].points[j % 8].y, 0.0001F);
        }
        for (j = 0; j < 18; j++) {
            CHECK_NEAR(strips[i].colors[j].argb.a, ((int[]){0, 128, 96, 64})[i],
                       1);
            CHECK_INT(strips[i].colors[j].argb.r, 0xff);
            CHECK_INT(strips[i].colors[j].argb.g, 0);
            CHECK_INT(strips[i].colors[j].argb.b, 0);
        }
    }
    CHECK_INT(source, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(destination, NJD_COLOR_BLENDING_BOTHSRCALPHA);
}

TEST(a_trail_keeps_16_rings)
{
    int i;

    setup();
    for (i = 0; i < 20; i++) {
        player.pos.x = i;
        strip_count = 0;
        knuckles_trail_draw(&player);
    }
    CHECK_INT(trail.count, 16);
    CHECK_INT(strip_count, 15);
    for (i = 0; i < 16; i++) {
        CHECK_NEAR(trail.rings[i].points[0].x, 26.5F - i, 0.001F);
    }
    frame_step = 1;
    knuckles_trail_draw(&player);
    CHECK_INT(strip_count, 15);
    CHECK_NEAR(trail.rings[1].points[0].x, 26.5F, 0.001F);
    knuckles_trail_clear();
    CHECK_INT(trail.count, 0);
}
