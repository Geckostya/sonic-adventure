/* modules/stg06/wind.c: the sky deck's bands of wind and its gusts, the
 * lift they give player 0, and the vane, the scraps and the lamps */
#include "check.h"

#include "stg06/wind.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)

NJS_POINT3 sky_deck_sky_pos;

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct task_motion hero_motion;
static struct task owners[WIND_GUSTS + 1];
static struct task_work owner_works[WIND_GUSTS + 1];
static Bool leaves, reached, editing, seen;
static int kills, trees, sprites, fogs, blends, lights;
static Float ground, view_radius, divided, material[4], sprite_size;
static NJS_OBJECT *last_tree;
static NJS_POINT3 drawn_at, drawn_side;

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, TASK);
    return leaves;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, TASK);
    kills++;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, TASK);
    return editing;
}

Bool collapse_reached(Float x, Float y, Float z)
{
    CHECK_FLOAT(x, IT->pos.x);
    CHECK_FLOAT(y, IT->pos.y);
    CHECK_FLOAT(z, IT->pos.z);
    return reached;
}

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    CHECK_FLOAT(x, hero.pos.x);
    CHECK_FLOAT(y, hero.pos.y + 2.5F);
    CHECK_FLOAT(z, hero.pos.z);
    CHECK_INT(slope->x | slope->y | slope->z, 0);
    return ground;
}

Float vector_length_squared(Float x, Float y, Float z)
{
    return (x * x) + (y * y) + (z * z);
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, IT->pos.x);
    CHECK_FLOAT(y, IT->pos.y);
    CHECK_FLOAT(z, IT->pos.z);
    view_radius = radius;
    return seen;
}

void draw_tree(NJS_OBJECT *object)
{
    last_tree = object;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_side = placed(1.0F, 0.0F, 0.0F);
    trees++;
}

void draw_divide_light(Float scale)
{
    divided = scale;
    lights++;
}

void draw_reset_light(void)
{
    CHECK_INT(lights, 1);
    lights = 0;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    material[0] = alpha;
    material[1] = red;
    material[2] = green;
    material[3] = blue;
}

void njColorBlendingMode(Int target, Int mode)
{
    if (target == NJD_SOURCE_COLOR) {
        CHECK_INT(mode, NJD_COLOR_BLENDING_INVSRCCOLOR);
    } else {
        CHECK_INT(target, NJD_DESTINATION_COLOR);
        CHECK_INT(mode, NJD_COLOR_BLENDING_ONE);
    }
    blends++;
}

void njFogDisable(void)
{
    CHECK_INT(fogs++, 0);
}

void njFogEnable(void)
{
    CHECK_INT(--fogs, 0);
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &signal_sprite);
    CHECK_INT(n, 0);
    CHECK_INT(attr, NJD_SPRITE_COLOR | NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA);
    CHECK_INT(fogs, 1);
    CHECK_FLOAT(sp->sx, sp->sy);
    sprite_size = sp->sx;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    sprites++;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* a task at 100, 200, 300, not yet stepped, in still air */
static void place(void (*step)(struct task *task))
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero, 0, sizeof hero);
    memset(&hero_motion, 0, sizeof hero_motion);
    sky_deck_wind_clear();
    player_work[0] = &hero;
    player_motion[0] = &hero_motion;
    leaves = reached = editing = FALSE;
    seen = TRUE;
    kills = trees = sprites = fogs = blends = lights = 0;
    ground = -1000.0F;
    sky_deck_sky_pos.y = 5000.0F;
    task_create(TASK_WORK, 2, step);
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
}

/* owner i's gust, at x and z */
static void gust(int i, Float x, Float z)
{
    owners[i].work = &owner_works[i];
    owner_works[i].pos.x = x;
    owner_works[i].pos.z = z;
    sky_deck_wind_gust_set(&owners[i]);
}

/* the bands with life left */
static int bands(void)
{
    int count = 0, i;

    for (i = 0; i < WIND_BANDS; i++) {
        count += wind_bands[i].life > 0;
    }
    return count;
}

/* ---- the bands ----------------------------------------------------------- */

TEST(the_wind_starts_still)
{
    place(sky_deck_wind_step);
    memset(wind_bands, 0x55, sizeof wind_bands);
    memset(wind_gusts, 0x55, sizeof wind_gusts);
    IT->timer = 9;
    run(1);
    CHECK_INT(IT->mode, WIND_RUN);
    CHECK_INT(IT->timer, 0);
    CHECK_FLOAT(sky_deck_wind_strength(0.0F, 0.0F), 0.0F);
    CHECK_FLOAT(sky_deck_wind_strength(-2000.0F, 0.0F), 0.0F);
}

TEST(a_band_starts_every_20_steps)
{
    place(sky_deck_wind_step);
    run(2);
    CHECK_INT(bands(), 0); /* a spent band is free on every other step */
    CHECK_INT(IT->timer, 0);
    run(1);
    CHECK_INT(bands(), 1);
    CHECK_INT(IT->timer, 19);
    CHECK_INT(wind_bands[9].life, 200);
    CHECK_FLOAT(wind_bands[9].x, 0.0F);
    CHECK_NEAR(wind_bands[9].strength, 30.0F, 1e-3F);
    CHECK_NEAR(wind_bands[9].width, 200.0F, 1e-3F);
    CHECK_NEAR(wind_bands[9].speed, 30.0F, 1e-3F);
    run(19);
    CHECK_INT(bands(), 1);
    CHECK_NEAR(wind_bands[9].x, 19.0F * 30.0F, 1e-2F);
    run(1);
    CHECK_INT(bands(), 2);
    CHECK_INT(wind_bands[8].life, 200);
}

TEST(a_bands_make_is_by_chance)
{
    place(sky_deck_wind_step);
    rolls[0] = 0.0F;
    rolls[1] = 0.25F;
    rolls[2] = 0.75F;
    run(3);
    CHECK_NEAR(wind_bands[9].strength, 20.0F, 1e-3F);
    CHECK_NEAR(wind_bands[9].width, 125.0F, 1e-2F);
    CHECK_NEAR(wind_bands[9].speed, 37.5F, 1e-2F);
}

TEST(no_band_starts_while_all_ten_blow)
{
    int i;

    place(sky_deck_wind_step);
    run(183);
    CHECK_INT(bands(), 10);
    run(20); /* 203: the first has a step left */
    CHECK_INT(wind_bands[9].life, 0);
    CHECK_INT(IT->timer, 0);
    run(1);
    CHECK_INT(wind_bands[9].life, -1);
    CHECK_NEAR(wind_bands[9].x, 201.0F * 30.0F, 0.1F);
    run(1);
    CHECK_INT(wind_bands[9].life, 200);
    CHECK_FLOAT(wind_bands[9].x, 0.0F);
    for (i = 0; i < 2000; i++) {
        run(1);
        CHECK(bands() >= 9);
    }
}

TEST(a_band_blows_a_hump_across_its_width)
{
    place(sky_deck_wind_step);
    wind_bands[3].life = 5;
    wind_bands[3].x = 1000.0F;
    wind_bands[3].width = 200.0F;
    wind_bands[3].strength = 30.0F;
    CHECK_FLOAT(sky_deck_wind_strength(-1000.0F, 0.0F), 0.0F);
    CHECK_NEAR(sky_deck_wind_strength(-950.0F, 9000.0F), 30.0F, 1e-2F);
    CHECK_NEAR(sky_deck_wind_strength(-900.0F, 0.0F), 60.0F, 1e-2F);
    CHECK_NEAR(sky_deck_wind_strength(-850.0F, 0.0F), 30.0F, 1e-2F);
    CHECK_FLOAT(sky_deck_wind_strength(-800.0F, 0.0F), 0.0F);
    CHECK_FLOAT(sky_deck_wind_strength(-1001.0F, 0.0F), 0.0F);
    wind_bands[4] = wind_bands[3]; /* and they add up */
    CHECK_NEAR(sky_deck_wind_strength(-900.0F, 0.0F), 120.0F, 1e-2F);
    wind_bands[4].life = -1;
    CHECK_NEAR(sky_deck_wind_strength(-900.0F, 0.0F), 120.0F, 1e-2F);
    wind_bands[4].life = 0;
    CHECK_NEAR(sky_deck_wind_strength(-900.0F, 0.0F), 60.0F, 1e-2F);
}

/* ---- the gusts ----------------------------------------------------------- */

TEST(a_gust_blows_2000_back_from_its_owner)
{
    place(sky_deck_wind_step);
    gust(0, 500.0F, 40.0F);
    CHECK_FLOAT(sky_deck_wind_strength(500.0F, 40.0F), 0.0F);
    CHECK_NEAR(sky_deck_wind_strength(-1500.0F, 40.0F), 75.0F, 1e-2F);
    CHECK_NEAR(sky_deck_wind_strength(-1410.0F, 40.0F), 60.0F, 1e-2F);
    CHECK_NEAR(sky_deck_wind_strength(-1500.0F, -80.0F), 45.0F, 1e-2F);
    CHECK_FLOAT(sky_deck_wind_strength(-1500.0F, 190.0F), 0.0F);
    gust(0, 700.0F, 40.0F); /* it goes with its owner */
    CHECK_FLOAT(sky_deck_wind_strength(-1500.0F, 40.0F), 0.0F);
    CHECK_NEAR(sky_deck_wind_strength(-1300.0F, 40.0F), 75.0F, 1e-2F);
    sky_deck_wind_gust_remove(&owners[1]); /* not one of these */
    CHECK_NEAR(sky_deck_wind_strength(-1300.0F, 40.0F), 75.0F, 1e-2F);
    sky_deck_wind_gust_remove(&owners[0]);
    CHECK_FLOAT(sky_deck_wind_strength(-1300.0F, 40.0F), 0.0F);
}

TEST(the_wind_stops_at_256)
{
    int i;

    place(sky_deck_wind_step);
    for (i = 0; i < 4; i++) {
        CHECK_NEAR(sky_deck_wind_strength(-2000.0F, 0.0F), 75.0F * (Float)i,
                   0.1F);
        gust(i, 0.0F, 0.0F);
    }
    CHECK_FLOAT(sky_deck_wind_strength(-2000.0F, 0.0F), 256.0F);
}

TEST(there_are_32_gusts)
{
    int i;

    place(sky_deck_wind_step);
    for (i = 0; i <= WIND_GUSTS; i++) {
        gust(i, 1000.0F * (Float)i, 0.0F);
    }
    CHECK_NEAR(sky_deck_wind_strength(29000.0F, 0.0F), 75.0F, 1e-2F);
    CHECK_FLOAT(sky_deck_wind_strength(30000.0F, 0.0F), 0.0F);
    sky_deck_wind_gust_remove(&owners[5]);
    gust(WIND_GUSTS, 32000.0F, 0.0F);
    CHECK_PTR(wind_gusts[5].owner, &owners[WIND_GUSTS]);
    CHECK_NEAR(sky_deck_wind_strength(30000.0F, 0.0F), 75.0F, 1e-2F);
}

TEST(a_gust_behind_a_freed_one_is_left_blowing)
{
    place(sky_deck_wind_step);
    gust(0, 0.0F, 0.0F);
    gust(1, 1000.0F, 0.0F);
    sky_deck_wind_gust_remove(&owners[0]);
    gust(1, 2000.0F, 0.0F); /* a second of its own */
    CHECK_NEAR(sky_deck_wind_strength(0.0F, 0.0F), 75.0F, 1e-2F);
    CHECK_NEAR(sky_deck_wind_strength(-1000.0F, 0.0F), 75.0F, 1e-2F);
    sky_deck_wind_gust_remove(&owners[1]);
    CHECK_FLOAT(sky_deck_wind_strength(0.0F, 0.0F), 0.0F);
    CHECK_NEAR(sky_deck_wind_strength(-1000.0F, 0.0F), 75.0F, 1e-2F);
}

/* ---- player 0's lift ----------------------------------------------------- */

TEST(the_wind_lifts_player_0)
{
    static const struct {
        Float ground, accel, after;
    } cases[] = {{-1000.0F, 0.0F, 0.3F},  {-1000.0F, -1.0F, -0.7F},
                 {-1000.0F, 0.1F, 0.3F},  {-97.5F, 0.0F, 0.3F},
                 {-97.4F, 0.0F, 0.225F},  {-1000.0F, 3.9F, 0.3F},
                 {-1000.0F, 4.0F, 0.12F}, {0.0F, 4.0F, 0.09F}};
    int i;

    for (i = 0; i < 8; i++) {
        place(sky_deck_wind_step);
        gust(0, 2000.0F, 0.0F);
        ground = cases[i].ground;
        hero_motion.accel.y = cases[i].accel;
        sky_deck_wind_lift_player();
        CHECK_NEAR(hero_motion.accel.y, cases[i].after, 1e-4F);
    }
    sky_deck_wind_clear();
    hero_motion.accel.y = 1.0F; /* still air takes what lift it had */
    sky_deck_wind_lift_player();
    CHECK_FLOAT(hero_motion.accel.y, 0.0F);
}

/* ---- the vane ------------------------------------------------------------ */

static void begin_vent(Bool wind)
{
    place(sky_deck_vent_step);
    IT->scl.x = 10.0F;
    IT->scl.y = 20.0F;
    IT->scl.z = 99.0F;
    if (wind) {
        gust(0, 2100.0F, 300.0F);
    }
    run(1);
    CHECK_INT(IT->mode, WIND_RUN);
    CHECK_FLOAT(IT->scl.z, 0.0F);
    CHECK_INT(trees, 1);
}

TEST(a_vane_swings_toward_its_lean)
{
    begin_vent(TRUE); /* 75 of wind leans it 2400 */
    run(1);
    CHECK_FLOAT(IT->scl.z, 20.0F);
    CHECK_INT(IT->ang.z, 20);
    IT->ang.z = 2399;
    run(1);
    CHECK_FLOAT(IT->scl.z, 40.0F);
    CHECK_INT(IT->ang.z, 2439);
    run(1);
    CHECK_FLOAT(IT->scl.z, 30.0F);
    CHECK_INT(IT->ang.z, 2469);
    begin_vent(FALSE);
    run(1);
    CHECK_FLOAT(IT->scl.z, -10.0F);
    CHECK_INT(IT->ang.z, -10);
    run(1);
    CHECK_FLOAT(IT->scl.z, 10.0F);
}

TEST(a_vane_bounces_at_its_ends)
{
    begin_vent(FALSE);
    IT->ang.z = 0x3fff;
    IT->scl.z = 110.0F;
    run(1);
    CHECK_INT(IT->ang.z, 0x4000);
    CHECK_FLOAT(IT->scl.z, -50.0F);
    IT->ang.z = -0x1fff;
    IT->scl.z = -120.0F;
    run(1);
    CHECK_INT(IT->ang.z, -0x2000);
    CHECK_FLOAT(IT->scl.z, 50.0F);
}

TEST(a_vane_draws_from_its_rest)
{
    begin_vent(FALSE);
    CHECK_FLOAT(view_radius, 250.0F);
    CHECK_PTR(last_tree, &sky_deck_vent_object);
    IT->ang.x = 0x3000;
    IT->ang.z = 0x1000;
    TASK->draw(TASK);
    CHECK_AT(drawn_at, 100.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_side, 100.0F, 201.0F, 300.0F);
    IT->ang.y = 0x4000;
    TASK->draw(TASK);
    CHECK_AT(drawn_side, 100.0F, 200.0F, 299.0F);
    seen = FALSE;
    TASK->draw(TASK);
    CHECK_INT(trees, 3);
    seen = TRUE;
    leaves = TRUE;
    run(1);
    CHECK_INT(trees, 3);
    TASK->destructor(TASK);
}

/* ---- the scraps ---------------------------------------------------------- */

TEST(a_scrap_blows_away_with_the_collapse)
{
    place(decal_step);
    reached = TRUE;
    run(1);
    CHECK_FLOAT(IT->pos.y, 200.0F);
    reached = FALSE;
    run(1);
    CHECK_FLOAT(IT->pos.y, 200.0F);
    reached = TRUE;
    run(2);
    CHECK_NEAR(IT->pos.x, 107.0F, 1e-3F);
    CHECK_NEAR(IT->pos.y, 206.8F, 1e-3F);
    CHECK_FLOAT(IT->pos.z, 300.0F);
    CHECK_INT(IT->ang.z, -0x200);
    CHECK_INT(trees, 4);
    TASK->destructor(TASK);
}

TEST(a_blown_scrap_never_comes_back)
{
    int mode, r;

    for (mode = 0; mode < 2; mode++) {
        for (r = 0; r < 2; r++) {
            place(decal_step);
            run(mode);
            leaves = TRUE;
            reached = r;
            run(1);
            CHECK_INT(kills, mode && r);
            CHECK_INT(trees, mode);
        }
    }
}

TEST(a_scrap_draws_the_model_it_picks)
{
    static const struct {
        Float pick;
        int model;
    } cases[] = {{-5.0F, 0},  {0.0F, 0},   {1.9F, 1},
                 {17.0F, 17}, {18.0F, 17}, {99.0F, 17}};
    int i;

    place(decal_step);
    IT->scl.y = 2.0F;
    for (i = 0; i < 6; i++) {
        IT->scl.z = cases[i].pick;
        run(1);
        CHECK_PTR(last_tree, decal_objects[cases[i].model]);
    }
    CHECK_FLOAT(view_radius, 50.0F);
    CHECK_FLOAT(divided, 2.0F);
    CHECK_INT(lights, 0);
    CHECK_AT(drawn_side, 102.0F, 200.0F, 300.0F);
    IT->ang.y = 0x4000; /* x first, then y, then z */
    IT->ang.x = 0x4000;
    TASK->draw(TASK);
    CHECK_AT(drawn_side, 100.0F, 200.0F, 298.0F);
    IT->ang.y = 0;
    IT->ang.z = 0x4000;
    TASK->draw(TASK);
    CHECK_AT(drawn_side, 100.0F, 202.0F, 300.0F);
    seen = FALSE;
    TASK->draw(TASK);
    CHECK_INT(trees, 8);
}

/* ---- the lamps ----------------------------------------------------------- */

TEST(a_lamp_fades_in_below_the_clouds_and_out_above)
{
    place(signal_step);
    IT->pos.y = 3600.0F;
    SIGNAL(IT)->alpha = 0.5F;
    run(1);
    CHECK_FLOAT(SIGNAL(IT)->alpha, 0.025F);
    run(19);
    CHECK_NEAR(SIGNAL(IT)->alpha, 0.5F, 1e-4F);
    run(30);
    CHECK_FLOAT(SIGNAL(IT)->alpha, 1.0F);
    IT->pos.y = 3601.0F;
    run(1);
    CHECK_NEAR(SIGNAL(IT)->alpha, 0.975F, 1e-5F);
    run(60);
    CHECK_FLOAT(SIGNAL(IT)->alpha, 0.0F);
    CHECK_INT(SIGNAL(IT)->steps, 111);
    CHECK_INT(sprites, 111);
    leaves = TRUE;
    run(1);
    CHECK_INT(sprites, 111);
    TASK->destructor(TASK);
}

TEST(a_lamp_pulses)
{
    static const struct {
        int steps;
        Bool editing;
        Float alpha;
    } cases[] = {{0, FALSE, 0.25F}, {1, FALSE, 0.5F}, {2, FALSE, 0.25F},
                 {3, FALSE, 0.0F},  {1, TRUE, 1.0F},  {0, TRUE, 0.5F}};
    int i;

    place(signal_step);
    IT->scl.x = 0.1F;
    IT->scl.y = 0.2F;
    IT->scl.z = 0.3F;
    IT->ang.x = 0x4000;
    IT->ang.y = 24;
    run(1);
    for (i = 0; i < 6; i++) {
        SIGNAL(IT)->alpha = 0.5F;
        SIGNAL(IT)->steps = (Uint8)cases[i].steps;
        editing = cases[i].editing;
        TASK->draw(TASK);
        CHECK_NEAR(material[0], cases[i].alpha, 1e-3F);
    }
    CHECK_FLOAT(material[1], 0.1F);
    CHECK_FLOAT(material[2], 0.2F);
    CHECK_FLOAT(material[3], 0.3F);
    CHECK_FLOAT(sprite_size, 1.5F);
    CHECK_FLOAT(view_radius, 20.0F);
    CHECK_AT(drawn_at, 100.0F, 200.0F, 300.0F);
    CHECK_INT(sprites, 7);
    CHECK_INT(blends, 14);
    CHECK_INT(fogs, 0);
    seen = FALSE;
    TASK->draw(TASK);
    CHECK_INT(sprites, 7);
}
