/* src/player/amy_effects.c: Amy's hearts, chicks and shocks */
#include <stdlib.h>

static int randoms[3];
static int random_next;

static int test_rand(void)
{
    return randoms[random_next++ % 3];
}

#include "check.h"
#include "fakes/xmtrx.h"

#define rand test_rand
#include "player/amy_effects.c"
#undef rand

#define UNIT (RAND_MAX + 1)

static NJS_MATRIX stack[8];
static struct task tasks[10];
static struct task_work works[10], player, camera;
static int made, room, kills, action;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 6);
    if (made >= room) {
        return NULL;
    }
    tasks[made].work = &works[made];
    tasks[made].step = step;
    return &tasks[made++];
}

void task_kill(struct task *of)
{
    kills++;
}

int amy_get_action(int player)
{
    CHECK_INT(player, 0);
    return action;
}

/* the drawing: what each draw saw */
static struct {
    NJS_SPRITE *sprite;
    int n;
    Uint32 attr;
    NJS_POINT3 at, x, y;
    Float alpha;
    int source, destination;
} draws[16];
static int draw_count, polygons, trees, leaves;
static Float alpha;
static int source, destination;
static NJS_POINT3 origins[16], xs[16], ys[16];

static void see(NJS_POINT3 *origin, NJS_POINT3 *x, NJS_POINT3 *y)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F}, ex = {1.0F, 0.0F, 0.0F},
               ey = {0.0F, 1.0F, 0.0F};

    njCalcPoint(NULL, &zero, origin);
    njCalcVector(NULL, &ex, x);
    njCalcVector(NULL, &ey, y);
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    alpha = a;
    CHECK_FLOAT(g, r);
    CHECK_FLOAT(b, r);
    CHECK_FLOAT(r, a == 0.0F && r == 0.0F ? 0.0F : 1.0F);
}

void njColorBlendingMode(Int target, Int mode)
{
    if (target == NJD_SOURCE_COLOR) {
        source = mode;
    } else {
        destination = mode;
    }
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    draws[draw_count].sprite = sp;
    draws[draw_count].n = n;
    draws[draw_count].attr = attr;
    draws[draw_count].alpha = alpha;
    draws[draw_count].source = source;
    draws[draw_count].destination = destination;
    see(&draws[draw_count].at, &draws[draw_count].x, &draws[draw_count].y);
    draw_count++;
}

void njDrawPolygon3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, shock_ring_quad);
    CHECK_INT(n, 4);
    CHECK_INT(attr, NJD_FILL | NJD_TRANSPARENT);
    CHECK_INT(source, NJD_COLOR_BLENDING_ONE);
    CHECK_INT(destination, NJD_COLOR_BLENDING_ONE);
    see(&origins[polygons % 16], &xs[polygons % 16], &ys[polygons % 16]);
    polygons++;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &amy_shock_object);
    see(&origins[0], &xs[0], &ys[0]);
    trees++;
}

Bool placement_try_leave(struct task *of)
{
    leaves++;
    return FALSE;
}

static void setup(void)
{
    njInitMatrix(stack, 8, 0);
    room = 10;
    player_work[0] = &player;
    camera_work = &camera;
    action = AMY_DIZZY;
}

TEST(a_burst_flings_eight_hearts_round_a_cone)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    int i;

    setup();
    amy_heart_burst(&pos, 0, 0);
    CHECK_INT(made, 8);
    for (i = 0; i < 8; i++) {
        Angle turn = (i + 1) * 0x2000;

        CHECK(tasks[i].step == heart_fall_step);
        CHECK_NEAR(works[i].scl.x, 0.4358F * njCos(turn), 0.001F);
        CHECK_NEAR(works[i].scl.y, 0.9F, 0.001F);
        CHECK_NEAR(works[i].scl.z, -0.4358F * njSin(turn), 0.001F);
        CHECK_NEAR(works[i].pos.x, 10.0F + (5.0F * works[i].scl.x), 0.001F);
        CHECK_NEAR(works[i].pos.y, 24.5F, 0.001F);
        CHECK_NEAR(works[i].pos.z, 30.0F + (5.0F * works[i].scl.z), 0.001F);
        CHECK_INT(works[i].ang.y, i * 0x2000);
        CHECK_INT(works[i].ang.z, 0x7000);
#ifdef SA_US
        CHECK(tasks[i].draw == heart_fall_draw);
#endif
    }
    CHECK_INT(_stack_size_, 1);
}

TEST(a_burst_tilts_and_stops_where_no_task_is_left)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    Float x = 0.0F;
    int i;

    setup();
    /* z turns the cone's y to -x */
    amy_heart_burst(&pos, 0, 0x4000);
    for (i = 0; i < 8; i++) {
        CHECK_NEAR(works[i].scl.x, -0.9F, 0.001F);
        x += works[i].scl.y;
    }
    CHECK_NEAR(x, 0.0F, 0.001F);
    made = 0;
    room = 3;
    /* and x turns it to z */
    amy_heart_burst(&pos, 0x4000, 0);
    CHECK_INT(made, 3);
    CHECK_NEAR(works[0].scl.z, 0.9F, 0.001F);
}

static void see_heart(void)
{
#ifdef SA_US
    tasks[0].draw(&tasks[0]);
#endif
}

TEST(a_falling_heart_falls_turns_swings_and_fades)
{
    static const Angle swings[] = {0x200, 0x400, 0x600, 0x800, 0x700};
    Angle z = 0x7000;
    int i;

    setup();
    task_create(TASK_WORK, 6, heart_fall_step);
    works[0].scl.x = 1.0F;
    works[0].scl.y = 0.9F;
    works[0].ang.z = 0x7000;
    for (i = 0; i < 5; i++) {
        heart_fall_step(&tasks[0]);
        z += swings[i];
        CHECK_INT(works[0].ang.x, swings[i]);
        CHECK_INT(works[0].ang.z, z);
        CHECK_INT(works[0].ang.y, 0x400 * (i + 1));
        CHECK_FLOAT(works[0].pos.x, i + 1.0F);
    }
    /* 0.85, 0.8, 0.75, 0.7, 0.65 */
    CHECK_NEAR(works[0].pos.y, 3.75F, 0.001F);
    works[0].ang.y = 0;
    works[0].ang.z = 0x4000;
    draw_count = 0;
#ifndef SA_US
    works[0].ang.x = -0x200;
    works[0].ang.y = -0x400;
    works[0].scl.x = works[0].scl.y = 0.0F;
    works[0].scl.y = 0.05F;
    heart_fall_step(&tasks[0]);
    CHECK_NEAR(draws[0].alpha, 0.8F, 0.0001F);
#else
    see_heart();
    CHECK_NEAR(draws[0].alpha, 1.0F - (5.0F / 30.0F), 0.0001F);
#endif
    CHECK_INT(draw_count, 1);
    CHECK_PTR(draws[0].sprite, &heart_sprite);
    CHECK_INT(draws[0].n, 0);
    CHECK_INT(draws[0].attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    CHECK_INT(draws[0].source, NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(draws[0].destination, NJD_COLOR_BLENDING_ONE);
    CHECK_NEAR(draws[0].at.x, 5.0F, 0.001F);
    CHECK_NEAR(draws[0].at.y, 3.75F, 0.001F);
    CHECK_NEAR(draws[0].x.y, 1.0F, 0.001F);
    CHECK_FLOAT(alpha, 0.0F);
}

TEST(a_falling_heart_lasts_30_steps)
{
    int i;

    setup();
    task_create(TASK_WORK, 6, heart_fall_step);
    for (i = 0; !kills && i < 99; i++) {
        draw_count = 0;
        heart_fall_step(&tasks[0]);
    }
    CHECK_NEAR(i, 30, 1);
    CHECK_INT(draw_count, 0);
}

TEST(a_heart_drifts_off_at_a_quarter_and_slows)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

    setup();
    randoms[0] = RAND_MAX;
    randoms[1] = randoms[2] = UNIT / 2;
    amy_heart_create(&pos);
    CHECK(tasks[0].step == heart_drift_step);
    CHECK_NEAR(works[0].scl.x, 0.25F, 0.0001F);
    CHECK_FLOAT(works[0].scl.y, 0.0F);
    CHECK_FLOAT(works[0].pos.z, 3.0F);
    heart_drift_step(&tasks[0]);
    CHECK_NEAR(works[0].pos.x, 1.225F, 0.0001F);
    heart_drift_step(&tasks[0]);
    CHECK_NEAR(works[0].pos.x, 1.4275F, 0.0001F);
    CHECK_INT(draw_count, 2);
    CHECK_NEAR(draws[1].at.x, 1.4275F, 0.0001F);
    CHECK_INT(draws[1].attr,
              NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE | NJD_SPRITE_COLOR);
    /* no way at all is taken as +x */
    randoms[0] = UNIT / 2;
    amy_heart_create(&pos);
    CHECK_FLOAT(works[1].scl.x, 0.25F);
    /* the other corners */
    randoms[0] = randoms[1] = randoms[2] = 0;
    amy_heart_create(&pos);
    CHECK_NEAR(works[2].scl.x, -0.14434F, 0.0001F);
    CHECK_NEAR(works[2].scl.y, -0.14434F, 0.0001F);
    CHECK_NEAR(works[2].scl.z, -0.14434F, 0.0001F);
    room = 3;
    amy_heart_create(&pos);
    CHECK_INT(made, 3);
}

TEST(a_drifting_heart_fades_in_and_out_over_15_steps)
{
    int i;

    setup();
    task_create(TASK_WORK, 6, heart_drift_step);
    works[0].scl.y = works[0].scl.z = 1.0F;
    for (i = 1; i < 15; i++) {
        Float off = (i / 15.0F) - 0.5F;

        draw_count = 0;
        heart_drift_step(&tasks[0]);
        CHECK_INT(draw_count, 1);
        CHECK_NEAR(draws[0].alpha, (0.25F - (off * off)) * 2.0F, 0.0001F);
        CHECK_FLOAT(works[0].scl.y, works[0].scl.z);
        CHECK_FLOAT(works[0].pos.y, works[0].pos.z);
    }
    CHECK_NEAR(works[0].scl.y, 0.2288F, 0.001F);
    for (; !kills && i < 99; i++) {
        heart_drift_step(&tasks[0]);
    }
    CHECK_NEAR(i, 16, 1);
}

TEST(chicks_fly_round_her_head_and_the_first_is_drawn_twice)
{
    int i;

    setup();
    player.pos.x = 100.0F;
    player.pos.y = 50.0F;
    camera.ang.y = 0x4000;
    works[0].ang.y = 0x3e00;
    tasks[0].work = &works[0];
    amy_chicks_step(&tasks[0]);
    CHECK_INT(works[0].ang.y, 0x4000);
    /* the known fault: a third of a turn cut short leaves room for a fourth */
    CHECK_INT(draw_count, 8);
    for (i = 0; i < 4; i++) {
        Angle ang = 0x4000 + (i * 0x5555);

        CHECK_NEAR(draws[i * 2].at.x, 100.0F + (3.0F * njSin(ang)), 0.001F);
        CHECK_NEAR(draws[i * 2].at.z, 3.0F * njCos(ang), 0.001F);
        CHECK_FLOAT(draws[i * 2].at.y, 62.0F);
        CHECK_PTR(draws[i * 2].sprite, &chick_sprite);
        CHECK_INT(draws[i * 2].n, 0);
        CHECK_INT(draws[i * 2].attr, NJD_SPRITE_ALPHA | NJD_SPRITE_VFLIP);
        /* the flash isn't turned to the camera */
        CHECK_INT(draws[(i * 2) + 1].n, 1);
        CHECK_NEAR(draws[(i * 2) + 1].alpha,
                   njSin(ang) < 0 ? -njSin(ang) : njSin(ang), 0.0001F);
        CHECK_INT(draws[(i * 2) + 1].source, NJD_COLOR_BLENDING_BOTHSRCALPHA);
        CHECK_NEAR(draws[(i * 2) + 1].x.x, 1.0F, 0.0001F);
        CHECK_NEAR(draws[(i * 2) + 1].at.x, draws[i * 2].at.x, 0.0001F);
    }
    CHECK_NEAR(draws[6].at.x, draws[0].at.x, 0.01F);
    CHECK_NEAR(draws[0].x.z, -1.0F, 0.001F);
    CHECK_INT(draws[0].destination, NJD_COLOR_BLENDING_INVSRCALPHA);
    CHECK_FLOAT(chick_sprite.sx, 1.0F);
    /* they swell and shrink by 0.3, four times a turn */
    works[0].ang.y = 0xe00;
    draw_count = 0;
    amy_chicks_step(&tasks[0]);
    CHECK_NEAR(chick_sprite.sx, 1.3F, 0.0001F);
    CHECK_NEAR(chick_sprite.sy, 1.3F, 0.0001F);
    CHECK_INT(_stack_size_, 1);
    draw_count = 0;
    frame_step = 1;
    amy_chicks_step(&tasks[0]);
    CHECK_INT(draw_count, 0);
}

TEST(once_she_is_steady_the_chicks_grow_and_shrink_away)
{
    Float size = 1.0F, growth = 0.2F;
    int i;

    setup();
    tasks[0].work = &works[0];
    tasks[0].step = amy_chicks_step;
    chick_sprite.sx = chick_sprite.sy = 1.0F;
    action = AMY_DIZZY + 1;
    for (i = 0; i < 18; i++) {
        draw_count = 0;
        tasks[0].step(&tasks[0]);
        CHECK(tasks[0].step == chicks_shrink_step);
        growth -= 0.025F;
        size += growth;
        CHECK_NEAR(chick_sprite.sx, size, 0.001F);
        CHECK_NEAR(chick_sprite.sy, size, 0.001F);
        CHECK_INT(draw_count, 8);
    }
    CHECK_INT(kills, 0);
    draw_count = 0;
    tasks[0].step(&tasks[0]);
    CHECK_INT(kills, 1);
    CHECK_INT(draw_count, 0);
}

TEST(with_no_player_the_chicks_end)
{
    setup();
    tasks[0].work = &works[0];
    player_work[0] = NULL;
    amy_chicks_step(&tasks[0]);
    CHECK_INT(kills, 1);
    chicks_shrink_step(&tasks[0]);
    CHECK_INT(kills, 2);
    CHECK_INT(draw_count, 0);
}

TEST(a_shock_ring_spreads_swells_and_fades)
{
    int i;

    setup();
    tasks[0].work = &works[0];
    works[0].pos.y = 7.0F;
    shock_ring_colors[0].argb.r = 255;
    shock_ring_colors[1].argb.g = 200;
    shock_ring_colors[3].argb.b = 100;
    amy_shock_ring_step(&tasks[0]);
    CHECK_FLOAT(works[0].scl.x, 3.5F);
    CHECK_FLOAT(works[0].scl.z, 3.5F);
    CHECK_NEAR(works[0].scl.y, 3.0F * njSin(0x8000 * 29 / 30), 0.001F);
    CHECK_INT(shock_ring_fade_colors[0].argb.r, 7);
    CHECK_INT(shock_ring_fade_colors[1].argb.g, 5);
    CHECK_INT(shock_ring_fade_colors[3].argb.b, 2);
    CHECK_INT(shock_ring_fade_colors[2].argb.b, 0);
    CHECK_INT(polygons, 12);
    for (i = 0; i < 12; i++) {
        CHECK_FLOAT(origins[i].y, 7.0F);
        CHECK_NEAR(xs[i].x, 3.5F * njCos(i * 0x1555), 0.001F);
        CHECK_NEAR(xs[i].z, -3.5F * njSin(i * 0x1555), 0.001F);
        CHECK_NEAR(ys[i].y, works[0].scl.y, 0.001F);
    }
    for (i = 2; i <= 15; i++) {
        amy_shock_ring_step(&tasks[0]);
    }
    CHECK_FLOAT(works[0].scl.x, 10.5F);
    CHECK_NEAR(works[0].scl.y, 3.0F, 0.001F);
    CHECK_INT(shock_ring_fade_colors[0].argb.r, 3);
    for (; !kills && i < 99; i++) {
        amy_shock_ring_step(&tasks[0]);
    }
    CHECK_NEAR(i, 31, 1);
    CHECK_INT(leaves, i - 2);
    CHECK_INT(polygons, 12 * (i - 2));
    CHECK_INT(_stack_size_, 1);
}

TEST(a_tilted_shock_turns_by_z_then_x)
{
    setup();
    tasks[0].work = &works[0];
    works[0].ang.z = 0x4000;
    amy_shock_ring_step(&tasks[0]);
    CHECK_NEAR(ys[0].x, -works[0].scl.y, 0.001F);
    CHECK_NEAR(xs[0].y, 3.5F, 0.001F);
    works[0].ang.x = 0x4000;
    works[0].mode = SHOCK_START;
    amy_shock_wave_step(&tasks[0]);
    CHECK_NEAR(ys[0].z, works[0].scl.y, 0.001F);
    CHECK_NEAR(xs[0].y, 3.5F, 0.001F);
}

TEST(a_shock_wave_spreads_as_the_ring_does)
{
    int i;

    setup();
    tasks[0].work = &works[0];
    works[0].pos.x = 4.0F;
    amy_shock_wave_step(&tasks[0]);
    CHECK_FLOAT(works[0].scl.x, 3.5F);
    CHECK_FLOAT(works[0].scl.z, 3.5F);
    CHECK_NEAR(works[0].scl.y, 3.0F * njSin(0x8000 * 29 / 30), 0.001F);
    CHECK_INT(trees, 1);
    CHECK_FLOAT(origins[0].x, 4.0F);
    CHECK_NEAR(xs[0].x, 3.5F, 0.001F);
    for (i = 2; !kills && i < 99; i++) {
        amy_shock_wave_step(&tasks[0]);
    }
    CHECK_NEAR(i, 32, 1);
    CHECK_INT(trees, i - 2);
    CHECK_INT(leaves, i - 2);
    kills = 0;
    works[0].mode = SHOCK_START;
    frame_step = 1;
    trees = 0;
    amy_shock_wave_step(&tasks[0]);
    CHECK_INT(trees, 0);
}
