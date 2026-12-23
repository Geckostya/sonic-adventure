/* modules/stg08/snow_slide.c: the two slides' chase, their shoves, the lower
 * one's rest and launch, and the spray, powder and clumps they throw */
#include "check.h"

#include <ninja.h>
#include <string.h>

/* the module steps a pointer as a Uint32, as wide as the host's here */
#define Uint32 size_t
#include "stg08/snow_slide.c"
#undef Uint32

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"
#include "modules/b_chaos0/reckon.h"

#include "modules/b_chaos0/placed.h"

#define LAUNCH 1
#define SPRAYS 2
#define POWDERS 8
#define CLUMPS 28
#define UPPER 40
#define UPPER_SPRAYS 41
#define ALL 47
#define COVER_POINTS 99

static NJS_MATRIX stack[16];
static struct task_work hero, second, camera;
static struct task_motion upper_motion;
static struct task rider;
static struct collision_work toucher;
static NJS_POINT3 lower_points[LOWER_POINTS], cover_points[COVER_POINTS + 5];
static NJS_MESHSET lower_mesh, upper_mesh;
static NJS_COLOR lower_uvs[8], upper_uvs[UPPER_UVS];
static NJS_MATERIAL cover_material;
static Bool editing;
static int clips, flown, flown_who, flown_steps, noises, destroyed, orphans;
static int cleared, draws, sprites, sprite_image;
static Float clip_far;
static NJS_VECTOR flown_speed;
static Angle flown_ang[3];
static NJS_MODEL *drawn[8];
static NJS_POINT3 drawn_at[8], drawn_up[8], sprite_at, sprite_side;

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    task->parent = parent;
    return task;
}

void task_destroy(struct task *task)
{
    CHECK(task != NULL);
    destroyed++;
}

void task_destroy_children(struct task *task)
{
    CHECK(task != NULL);
    orphans++;
}

/* the tests step each thing it throws apart */
void task_step_children(struct task *task)
{
    CHECK(task != NULL);
}

void njClipZ(Float n, Float f)
{
    CHECK_FLOAT(n, -3.0F);
    clip_far = f;
    clips++;
}

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    flown_who = player;
    flown_speed = *speed;
    memcpy(flown_ang, ang, sizeof flown_ang);
    flown_steps = steps;
    flown++;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    (void)id;
    (void)x;
    (void)y;
    (void)z;
    CHECK_INT(se, SE_SLIDE);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 96);
    CHECK_INT(updates, 2);
    noises++;
    return 0;
}

void object_clear_touch(struct task_work *work, struct task_motion *motion)
{
    CHECK(work != NULL);
    CHECK_PTR(motion, NULL);
    cleared++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_model(NJS_MODEL *model)
{
    CHECK(draws < 8);
    drawn[draws] = model;
    drawn_at[draws] = placed(0.0F, 0.0F, 0.0F);
    drawn_up[draws] = placed(0.0F, 1.0F, 0.0F);
    draws++;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK(sprite == &slide_spray_sprite || sprite == &snowfall_sprite);
    CHECK_INT((int)attr, NJD_SPRITE_ALPHA);
    sprite_image = n;
    sprite_at = placed(0.0F, 0.0F, 0.0F);
    sprite_side = placed(1.0F, 0.0F, 0.0F);
    sprites++;
}

static void begin(void)
{
    int i;

    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&second, 0, sizeof second);
    memset(&camera, 0, sizeof camera);
    memset(lower_uvs, 0, sizeof lower_uvs);
    memset(upper_uvs, 0, sizeof upper_uvs);
    memset(&cover_material, 0, sizeof cover_material);
    memset(cover_points, 0, sizeof cover_points);
    for (i = 0; i < LOWER_POINTS; i++) {
        lower_points[i].y = (Float)i;
    }
    for (i = 0; i < RIPPLES; i++) {
        lower_slide_ripples[i] = 100.0F * (Float)i;
    }
    lower_mesh.nbMesh = 2;
    lower_mesh.vertuv = lower_uvs;
    upper_mesh.vertuv = upper_uvs;
    lower_slide_model.points = lower_points;
    lower_slide_model.meshsets = &lower_mesh;
    upper_slide_model.meshsets = &upper_mesh;
    lower_slide_cover_model.points = cover_points;
    lower_slide_cover_model.mats = &cover_material;
    cover_material.attr_texId = 5;
    player_work[0] = &hero;
    player_work[1] = &second;
    camera_work = &camera;
    editing = FALSE;
    clips = flown = flown_who = flown_steps = noises = destroyed = 0;
    orphans = cleared = draws = sprites = 0;
    frame_step = 0;
    task_create(TASK_WORK, 3, snow_slide_step);
    STEP_CHILD(0);
    children[UPPER].task.motion = &upper_motion;
}

static void step(int i)
{
    draws = 0;
    STEP_CHILD(i);
}

static void run(int i, int count)
{
    while (count-- > 0) {
        step(i);
    }
}

TEST(it_makes_both_slides_and_their_snow)
{
    int i;

    snow_slide_released = 1;
    begin();
    CHECK_INT(made, ALL);
    CHECK_INT(snow_slide_released, 0);
    CHECK_AT(CHILD(0)->pos, -469.0F, -607.0F, -266.0F);
    CHECK_FLOAT(children[0].collision.radius, 650.0F);
    CHECK_INT(cover_material.attr_texId, 0);
    CHECK_FLOAT(lower_slide_rest_heights[71], 71.0F);
    CHECK_AT(CHILD(LAUNCH)->pos, -5350.0F, -3325.0F, -2100.0F);
    CHECK_INT(children[LAUNCH].collision.kind, COLLISION_OBJECT);
    CHECK_AT(CHILD(UPPER)->pos, 341.0F, 583.0F, 45.0F);
    for (i = 0; i < 6; i++) {
        CHECK_INT(SPRAY(CHILD(SPRAYS + i))->slide, SPRAY_LOWER);
        CHECK_INT(SPRAY(CHILD(SPRAYS + i))->count, i * 2);
        CHECK_INT(SPRAY(CHILD(UPPER_SPRAYS + i))->slide, SPRAY_UPPER);
        CHECK_PTR(children[UPPER_SPRAYS + i].task.parent,
                  &children[UPPER].task);
    }
    for (i = 0; i < 12; i++) {
        CHECK_INT(CLUMP(CHILD(CLUMPS + i))->kind, i < 10 ? 0 : i - 9);
    }
}

/* ---- the upper slide ----------------------------------------------------- */

TEST(the_upper_slide_waits_for_its_release)
{
    begin();
    hero.pos.y = 583.0F;
    run(UPPER, 10);
    CHECK_AT(CHILD(UPPER)->pos, 341.0F, 583.0F, 45.0F);
    CHECK_INT(noises, 10);
    CHECK_INT(upper_uvs[0].tex.v, 120);
    CHECK_INT(upper_uvs[UPPER_UVS - 1].tex.v, 120);
    CHECK_PTR(drawn[0], &upper_slide_model);
    snow_slide_release();
    run(UPPER, 1);
    /* along its heading and down, slowing as it nears him */
    CHECK_NEAR(VARS(CHILD(UPPER))->speed, 0.71F, 1e-4F);
    CHECK_NEAR(CHILD(UPPER)->pos.x, 341.0F + (njSin(0xb180) * 0.71F), 1e-3F);
    CHECK_NEAR(CHILD(UPPER)->pos.y, 583.0F - (njSin(0x2e80) * 0.71F), 1e-3F);
    CHECK_NEAR(CHILD(UPPER)->pos.z, 45.0F + (njCos(0xb180) * 0.71F), 1e-3F);
    run(UPPER, 10);
    CHECK_NEAR(VARS(CHILD(UPPER))->speed, 0.13F, 1e-3F);
}

TEST(the_upper_slide_catches_up)
{
    begin();
    snow_slide_release();
    hero.pos.y = -400.0F;
    run(UPPER, 30);
    CHECK_NEAR(VARS(CHILD(UPPER))->speed, 4.0F, 0.11F);
    CHECK_INT(flown, 0);
}

/* player 0 this far from slide i, at a bearing off the slide's heading */
static void stand_off(int i, Float distance, int bearing)
{
    int ang = CHILD(i)->ang.y + bearing;

    hero.pos.x = CHILD(i)->pos.x + (njSin(ang) * distance);
    hero.pos.y = CHILD(i)->pos.y;
    hero.pos.z = CHILD(i)->pos.z + (njCos(ang) * distance);
    hero.ang.x = 0x111;
    hero.ang.z = 0x222;
}

TEST(a_slide_shoves_him_out_of_its_way)
{
    static const struct {
        int bearing, off;
    } shoves[] = {{0, 0},           {0x500, 0},       {-0x500, 0},
                  {0x700, -0x1000}, {-0x700, 0x1000}, {0x3000, -0x1000}};
    int i;

    for (i = 0; i < 12; i++) {
        int slide = i < 6 ? UPPER : 0;
        int heading;

        begin();
        snow_slide_release();
        children[0].task.step = lower_slide_step;
        heading = CHILD(slide)->ang.y;
        stand_off(slide, slide ? 241.0F : 206.0F, shoves[i % 6].bearing);
        run(slide, 1);
        CHECK_INT(flown, 0);
        begin();
        snow_slide_release();
        children[0].task.step = lower_slide_step;
        stand_off(slide, slide ? 239.0F : 204.0F, shoves[i % 6].bearing);
        run(slide, 1);
        CHECK_INT(flown, 1);
        CHECK_INT(flown_who, 0);
        CHECK_INT(flown_steps, 10);
        CHECK_AT(flown_speed, 7.5F, 0.0F, 0.0F);
        CHECK_INT(flown_ang[0], 0x111);
        CHECK_INT(flown_ang[2], 0x222);
        /* the upper slide's bearing is never brought back within a turn, so
         * it shoves him to one side wherever he is */
        CHECK_INT((Sint16)(flown_ang[1] - heading),
                  slide == UPPER ? 0x1000 : shoves[i % 6].off);
        CHECK_FLOAT(VARS(CHILD(slide))->speed, 1.5F);
    }
}

TEST(the_upper_slide_drops_off_the_edge)
{
    begin();
    CHILD(UPPER)->pos.y = -251.0F;
    CHILD(UPPER)->ang.y = 0x4000 - 20;
    run(UPPER, 1);
    CHECK_AT(CHILD(UPPER)->pos, 343.0F, -255.0F, 45.0F);
    CHECK_INT(CHILD(UPPER)->ang.z, 0x2e80 + 64);
    CHECK_NEAR(VARS(CHILD(UPPER))->stretch, 1.05F, 1e-5F);
    run(UPPER, 100);
    CHECK_FLOAT(CHILD(UPPER)->pos.y, -503.0F);
    CHECK_NEAR(VARS(CHILD(UPPER))->stretch, 1.0F + (0.05F * 63.0F), 1e-3F);
    hero.pos.y = -1500.0F;
    run(UPPER, 1);
    CHECK_INT(destroyed, 0);
    hero.pos.y = -1500.5F;
    run(UPPER, 1);
    CHECK_INT(destroyed, 1);
    CHECK_FLOAT(clip_far, -300.0F);
    children[UPPER].task.destructor(&children[UPPER].task);
    CHECK_INT(orphans, 1);
}

TEST(the_upper_slide_draws_stretched)
{
    begin();
    CHILD(UPPER)->ang.x = -640;
    CHILD(UPPER)->ang.y = 0;
    CHILD(UPPER)->ang.z = 0x1400 + 0x4000;
    VARS(CHILD(UPPER))->stretch = 3.0F;
    draws = 0;
    children[UPPER].task.draw(&children[UPPER].task);
    CHECK_AT(drawn_up[0], 338.0F, 583.0F, 45.0F);
}

/* ---- the lower slide ----------------------------------------------------- */

TEST(the_lower_slide_waits_until_he_is_below)
{
    begin();
    hero.pos.y = -701.0F;
    run(0, 3);
    CHECK(children[0].task.step == lower_slide_wait);
    snow_slide_release();
    hero.pos.y = -700.0F;
    run(0, 1);
    CHECK(children[0].task.step == lower_slide_wait);
    CHECK_INT(noises, 0);
    hero.pos.y = -701.0F;
    run(0, 1);
    CHECK(children[0].task.step == lower_slide_step);
    CHECK(children[0].task.draw == lower_slide_draw);
}

static void begin_lower(void)
{
    begin();
    children[0].task.step = lower_slide_step;
    children[0].task.draw = lower_slide_draw;
    hero.pos.x = 5000.0F;
    hero.pos.y = -800.0F;
}

TEST(the_lower_slide_chases_without_limit)
{
    begin_lower();
    run(0, 1);
    CHECK_NEAR(VARS(CHILD(0))->speed, 2.68F, 1e-4F);
    CHECK_AT(CHILD(0)->pos, -469.0F - (2.68F * 0.93361F),
             -607.0F - (2.68F * 0.52988F), -266.0F - (2.68F * 0.35828F));
    CHECK_INT(registered, 1);
    CHECK_INT(cleared, 1);
    CHECK_INT(noises, 1);
    CHECK_PTR(drawn[0], &lower_slide_model);
    CHECK_PTR(drawn[1], &lower_slide_cover_model);
    run(0, 49);
    CHECK_NEAR(VARS(CHILD(0))->speed, 11.5F, 1e-2F);
    stand_off(0, 290.0F, 0); /* near, it slows */
    run(0, 1);
    CHECK_NEAR(VARS(CHILD(0))->speed, 11.1F, 1e-2F);
    editing = TRUE;
    run(0, 1);
    CHECK_INT(registered, 51);
}

TEST(ripples_run_down_the_lower_slide)
{
    begin_lower();
    run(0, 1);
    CHECK_NEAR(lower_points[0].y, 100.0F, 1e-3F);
    CHECK_NEAR(lower_points[7].y, 107.0F, 1e-3F);
    CHECK_NEAR(lower_points[8].y, 308.0F, 1e-3F);
    CHECK_NEAR(lower_points[56].y, 156.0F, 1e-3F); /* round again */
    run(0, 3);
    CHECK_NEAR(lower_points[0].y, 100.0F, 1e-3F);
    run(0, 1);
    CHECK_NEAR(lower_points[0].y, 200.0F, 1e-3F);
    CHECK_INT(lower_uvs[0].tex.v, -80);
    CHECK_INT(lower_uvs[7].tex.v, -80);
    children[0].task.destructor(&children[0].task);
    CHECK_FLOAT(lower_points[0].y, 0.0F);
    CHECK_FLOAT(lower_points[71].y, 71.0F);
    CHECK_INT(orphans, 1);
}

TEST(its_cover_steps_through_its_textures)
{
    int i;

    begin_lower();
    for (i = 1; i <= 40; i++) {
        run(0, 1);
        CHECK_INT((int)cover_material.attr_texId, (i / 2) % 8);
    }
}

TEST(the_lower_slide_comes_to_rest)
{
    begin_lower();
    run(0, 2);
    CHILD(0)->pos.y = -3386.0F;
    run(0, 1);
    CHECK_INT(CHILD(0)->flags & LOWER_RESTING, LOWER_RESTING);
    CHECK_FLOAT(CHILD(0)->pos.y, -3385.0F);
    CHECK_FLOAT(clip_far, -1800.0F);
    CHECK_INT(clips, 1);
    CHECK_FLOAT(VARS(CHILD(0))->speed, REST_SPEED);
    CHECK_FLOAT(lower_points[0].y, -5.0F);
    CHECK_FLOAT(lower_points[8].y, 4.0F);
    CHECK_FLOAT(lower_points[39].y, 38.0F);
    CHECK_FLOAT(lower_points[40].y, 40.0F);
    CHECK_FLOAT(cover_points[3].y, 0.0F);
    CHECK_FLOAT(cover_points[4].y, -1.0F);
    CHECK_FLOAT(cover_points[8].y, -5.0F);
    CHECK_FLOAT(cover_points[9].y, 0.0F);
    CHECK_FLOAT(cover_points[13].y, -1.0F);
    CHECK_FLOAT(cover_points[98].y, -5.0F);
    run(0, 60);
    CHECK_INT(CHILD(0)->timer, SINK_END);
    CHECK_FLOAT(lower_points[0].y, -5.0F * 32.0F);
    CHECK_INT(clips, 1);
    CHECK_FLOAT(CHILD(0)->pos.y, -3385.0F);
    hero.pos.y = -5000.5F;
    run(0, 1);
    CHECK_INT(destroyed, 1);
}

TEST(at_rest_its_cover_lies_ahead)
{
    begin_lower();
    CHILD(0)->pos.x = CHILD(0)->pos.y = CHILD(0)->pos.z = 0.0F;
    CHILD(0)->ang.x = CHILD(0)->ang.z = 0;
    CHILD(0)->ang.y = 0x4000;
    draws = 0;
    children[0].task.draw(&children[0].task);
    CHECK_AT(drawn_at[1], 0.0F, 0.0F, 0.0F);
    CHILD(0)->flags |= LOWER_RESTING;
    draws = 0;
    children[0].task.draw(&children[0].task);
    CHECK_AT(drawn_at[0], 0.0F, 0.0F, 0.0F);
    CHECK_AT(drawn_at[1], 15.0F, 0.0F, 0.0F);
}

/* ---- the launch ---------------------------------------------------------- */

TEST(the_launch_throws_a_player_on_land)
{
    begin();
    rider.work = &second;
    toucher.owner = &rider;
    toucher.kind = COLLISION_ENEMY;
    PLAYER_VARS(&second)->player = 1;
    second.ang.x = 0x33;
    second.flags = PLAYER_ON_LAND;
    children[LAUNCH].collision.hit = &toucher;
    children[LAUNCH].collision.flags |= COLLISION_HIT;
    run(LAUNCH, 1);
    CHECK_INT(flown, 0);
    toucher.kind = COLLISION_PLAYER;
    second.flags = 0;
    run(LAUNCH, 1);
    CHECK_INT(flown, 0);
    second.flags = PLAYER_ON_LAND;
    run(LAUNCH, 1);
    CHECK_INT(flown, 1);
    CHECK_INT(flown_who, 1);
    CHECK_INT(flown_steps, 60);
    CHECK_INT(flown_ang[0], 0x33);
    CHECK_INT(flown_ang[1], LOWER_HEADING);
    CHECK_AT(flown_speed, 15.0F, 0.0F, 0.0F);
    CHECK_FLOAT(clip_far, -1800.0F);
    CHECK_INT(registered, 3);
    CHECK_INT(cleared, 3);
}

/* ---- the snow ------------------------------------------------------------ */

TEST(the_spray_keeps_its_bearing)
{
    begin();
    CHILD(SPRAYS)->ang.y = 0x4000;
    CHILD(SPRAYS)->pos.y = 0.0F;
    hero.pos.y = 20.0F;
    run(SPRAYS, 1);
    CHECK_AT(CHILD(SPRAYS)->pos, -469.0F + 220.0F, -607.0F + 10.0F - 50.0F,
             -266.0F);
    /* it began at 0, so it starts again */
    CHECK_INT(SPRAY(CHILD(SPRAYS))->count, 13);
    CHECK_INT(sprite_image, 6);
    CHILD(UPPER_SPRAYS + 1)->ang.y = 0;
    run(UPPER_SPRAYS + 1, 1);
    CHECK_AT(CHILD(UPPER_SPRAYS + 1)->pos, 341.0F, 583.0F + 10.0F - 150.0F,
             45.0F + 230.0F);
    CHECK_INT(SPRAY(CHILD(UPPER_SPRAYS + 1))->count, 1);
    sprites = 0;
    frame_step = 1;
    children[SPRAYS].task.draw(&children[SPRAYS].task);
    CHECK_INT(sprites, 0);
}

TEST(a_spray_starts_again_at_12_to_15)
{
    static const Float shares[] = {0.0F, 0.26F, 0.51F, 0.99F};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        roll_all(shares[i]);
        run(SPRAYS, 1);
        CHECK_INT(SPRAY(CHILD(SPRAYS))->count, 15 - i);
    }
}

/* where a throw at speed 2.5 and this pitch starts, and how fast it goes */
static void check_thrown(int i, int pitch, Float pace, Float ahead, Float up,
                         Float drop)
{
    Float side = njSin(pitch) * pace, rise = njCos(pitch) * pace;
    Float x = side * njSin(LOWER_HEADING + 0x4000);
    Float z = side * njCos(LOWER_HEADING + 0x4000);

    CHECK_AT(CHILD(i)->scl, x, rise, z);
    CHECK_AT(CHILD(i)->pos, -469.0F + (x * up) - (LOWER_X * ahead),
             -607.0F - (LOWER_Y * drop),
             -266.0F + (z * up) - (LOWER_Z * ahead));
}

TEST(the_powder_flies_out_and_is_thrown_again)
{
    begin();
    check_thrown(POWDERS, 0, 5.0F, 200.0F, 25.0F, 200.0F);
    CHILD(0)->scl.x = 1.0F;
    CHILD(0)->scl.y = 2.0F;
    CHILD(0)->scl.z = 3.0F;
    CHILD(POWDERS)->pos.x = 0.0F;
    CHILD(POWDERS)->pos.y = -607.0F - 40.0F;
    CHILD(POWDERS)->pos.z = 0.0F;
    camera.ang.y = 0x4000;
    run(POWDERS, 1);
    CHECK_AT(CHILD(POWDERS)->pos, 1.0F + CHILD(POWDERS)->scl.x, -640.0F,
             3.0F + CHILD(POWDERS)->scl.z);
    CHECK_FLOAT(POWDER(CHILD(POWDERS))->scale, 4.0F);
    CHECK_NEAR(sprite_side.z, sprite_at.z - 4.0F, 1e-2F);
    CHILD(POWDERS)->pos.y = -607.0F + 8.0F;
    run(POWDERS, 1);
    CHECK_NEAR(POWDER(CHILD(POWDERS))->scale, 1.0F, 1e-3F);
    CHILD(POWDERS)->pos.y = -607.0F + 25.5F;
    sprites = 0;
    roll_all(0.0F);
    run(POWDERS, 1);
    CHECK_INT(sprites, 0);
    check_thrown(POWDERS, -0x3000, 5.0F, 200.0F, 25.0F, 200.0F);
}

TEST(each_clump_has_its_own_side)
{
    begin();
    roll_all(0.0F);
    CHILD(CLUMPS)->pos.y = CHILD(CLUMPS + 10)->pos.y = 1000.0F;
    CHILD(CLUMPS + 11)->pos.y = 1000.0F;
    run(CLUMPS, 1);
    run(CLUMPS + 10, 1);
    run(CLUMPS + 11, 1);
    check_thrown(CLUMPS, -0x3000, 2.5F, 200.0F, 10.0F, 225.0F);
    check_thrown(CLUMPS + 10, -0x3000, 2.5F, 230.0F, 50.0F, 225.0F);
    check_thrown(CLUMPS + 11, (int)(70.0F * ANGLE_PER_DEGREE) - 0x3000, 2.5F,
                 230.0F, 50.0F, 225.0F);
    CHECK_INT(CHILD(CLUMPS)->ang.y, 0xa00);
    roll_all(0.99F); /* whatever the roll, one spin */
    CHILD(CLUMPS)->pos.y = 1000.0F;
    run(CLUMPS, 1);
    CHECK_INT(CHILD(CLUMPS)->ang.y, 0xa00);
}

TEST(clumps_follow_the_slide_a_little)
{
    int i;

    begin();
    CHILD(0)->scl.x = 64.0F;
    CHILD(0)->scl.y = 2.0F;
    CHILD(0)->scl.z = -64.0F;
    for (i = 0; i < 2; i++) {
        struct task_work *clump = CHILD(CLUMPS + (i * 10));

        clump->pos.x = clump->pos.z = 0.0F;
        clump->pos.y = -607.0F + 40.0F;
        clump->scl.y = 1.0F;
        run(CLUMPS + (i * 10), 1);
        CHECK_AT(clump->pos, i ? 1.0F : 32.0F, -564.0F, i ? -1.0F : -32.0F);
        CHECK_INT(clump->ang.z, -0xa00);
        CHECK_PTR(drawn[0], i ? &slide_clump_model : &slide_small_clump_model);
        CHECK_AT(drawn_at[0], i ? 1.0F : 32.0F, -564.0F, i ? -1.0F : -32.0F);
        run(CLUMPS + (i * 10), 1); /* too high now */
        CHECK_INT(draws, 0);
    }
}
