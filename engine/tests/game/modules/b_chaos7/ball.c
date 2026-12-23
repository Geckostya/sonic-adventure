/* modules/b_chaos7/ball.c: the ball of light's fall and splash */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos7/ball.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct task_work hero, body, view;
struct task_work *camera_work = &view;
static int fogs, saves, sprites, frame_shown, hits, destroyed, actions;
static NJS_POINT3 at, side, hit_at;
static Float alpha, frame_drawn, scales[5];

void njFogDisable(void)
{
    fogs--;
}

void njFogEnable(void)
{
    fogs++;
}

void draw_control_save(void)
{
    saves++;
}

void draw_control_restore(void)
{
    saves--;
}

void draw_set_material(Float a, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red + green + blue, 0.0F);
    if (saves > 0) {
        alpha = a;
    } else {
        CHECK_FLOAT(a, 0.0F);
    }
}

void set_material(NJS_ARGB *mat)
{
    CHECK_FLOAT(mat->r, 1.0F);
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(se, 443);
    CHECK_INT(id + priority, 0);
    CHECK_INT(volume, 120);
    hit_at.x = x;
    hit_at.y = y;
    hit_at.z = z;
    hits++;
    return 0;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    destroyed++;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &ball_sprite);
    CHECK_INT((int)attr, (int)(NJD_SPRITE_COLOR | NJD_SPRITE_ALPHA));
    frame_shown = (int)n;
    at = placed(0.0F, 0.0F, 0.0F);
    side = placed(0.0F, 0.0F, 1.0F);
    sprites++;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    NJS_ACTION *parts[5];
    int i;

    parts[0] = &ball_splash_0_action;
    parts[1] = &ball_splash_1_action;
    parts[2] = &ball_splash_2_action;
    parts[3] = &ball_splash_3_action;
    parts[4] = &ball_splash_4_action;
    for (i = 0; parts[i] != action; i++) {
        CHECK(i < 4);
    }
    CHECK_INT(saves, 1);
    scales[i] = placed(1.0F, 0.0F, 0.0F).x - placed(0.0F, 0.0F, 0.0F).x;
    frame_drawn = frame;
    actions++;
}

static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&body, 0, sizeof body);
    memset(&view, 0, sizeof view);
    player_work[0] = &hero;
    boss_work = &body;
    body.pos.x = 100.0F;
    body.pos.y = 50.0F;
    hero.pos.x = 1100.0F;
    hero.pos.y = 20.0F;
    frame_step = 0;
    fogs = saves = sprites = hits = destroyed = actions = 0;
    chaos7_ball_create();
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static int until(int mode)
{
    int count = 0;

    while (CHILD(0)->mode != mode) {
        STEP_CHILD(0);
        CHECK(++count < 200);
    }
    return count;
}

TEST(it_flies_at_a_place_short_of_the_player)
{
    begin();
    CHECK_AT(CHILD(0)->pos, 100.0F, 600.0F, 0.0F);
    CHECK_AT(children[0].motion.speed, 30.0F * 850.0F / 1040.43F,
             -30.0F * 600.0F / 1040.43F, 0.0F);
    children_begin();
    hero.pos.x = 100.0F;
    hero.pos.z = -950.0F;
    chaos7_ball_create();
    CHECK_AT(children[0].motion.speed, 0.0F, -18.0F, -24.0F);
    children_begin();
    no_tasks = TRUE;
    chaos7_ball_create();
    CHECK_INT(made, 0);
}

TEST(it_falls_and_hits_the_sea)
{
    int i;

    begin();
    step(1);
    CHECK_INT(children[0].collision.kind, COLLISION_ITEM);
    CHECK_FLOAT(children[0].collision.radius, 200.0F);
    CHECK_INT(sprites, 0);
    for (i = 1; i <= 10; i++) {
        static const int frames[] = {0, 1, 1, 2, 2, 1, 1, 2, 2, 1};

        step(1);
        CHECK_INT(frame_shown, frames[i - 1]);
    }
    CHECK_FLOAT(children[0].shapes[0].radius, 80.0F);
    CHECK_INT(actions, 0);
    CHECK_INT(until(BALL_HIT), 25);
    CHECK_INT(hits, 1);
    CHECK_NEAR(hit_at.x, 100.0F + (35.0F * 24.509F), 0.1F);
    CHECK_NEAR(hit_at.y, 600.0F - (35.0F * 17.3005F), 0.1F);
    CHECK_FLOAT(children[0].shapes[0].radius, 120.0F);
    CHECK_INT(frame_shown, 0);
    CHECK_INT(actions, 5);
    CHECK_FLOAT(frame_drawn, 1.0F);
    CHECK_INT(registered, 35);
}

TEST(it_flashes_and_splashes)
{
    int i;

    begin();
    until(BALL_HIT);
    for (i = 1; i < 10; i++) {
        step(1);
        CHECK_INT(frame_shown, i / 2);
        CHECK_FLOAT(frame_drawn, 1.0F);
    }
    sprites = 0;
    step(1);
    CHECK_INT(CHILD(0)->mode, BALL_SPLASHING);
    CHECK_INT(sprites, 0);
    step(68);
    CHECK_FLOAT(frame_drawn, 35.0F);
    CHECK(alpha == 0.0F);
    step(14);
    CHECK_FLOAT(frame_drawn, 42.0F);
    CHECK_NEAR(alpha, -0.5F, 1e-4F);
    step(13);
    CHECK_INT(destroyed, 0);
    step(1);
    CHECK_INT(destroyed, 1);
    CHECK_INT(fogs, 0);
    CHECK_INT(saves, 0);
}

TEST(two_parts_of_the_splash_draw_larger)
{
    begin();
    until(BALL_HIT);
    CHILD(0)->scl.x = 2.0F;
    step(1);
    CHECK_NEAR(scales[0], 2.0F, 1e-3F);
    CHECK_NEAR(scales[1], 2.0F, 1e-3F);
    CHECK_NEAR(scales[2], 8.0F, 1e-3F);
    CHECK_NEAR(scales[3], 8.0F, 1e-3F);
    CHECK_NEAR(scales[4], 2.0F, 1e-3F);
    frame_step = 1;
    actions = sprites = 0;
    step(1);
    CHECK_INT(actions + sprites, 0);
}

TEST(its_column_plays_five_textures)
{
    int i;

    begin();
    for (i = 0; i < 5; i++) {
        ball_sprite_textures[i].texaddr = 10 + (Uint32)i;
    }
    step(1);
    for (i = 1; i <= 24; i++) {
        step(1);
        CHECK_INT((int)ball_splash_textures[0].texaddr, 10 + ((i / 2) % 5));
    }
}

TEST(its_sprite_faces_the_camera)
{
    begin();
    step(2);
    CHECK_AT(side, at.x, at.y, at.z + 1.0F);
    view.ang.y = 0x4000;
    step(1);
    CHECK_AT(side, at.x + 1.0F, at.y, at.z);
    view.ang.x = 0x4000;
    step(1);
    CHECK_AT(side, at.x, at.y - 1.0F, at.z);
}
