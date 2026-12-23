/* modules/b_chaos0/rain.c: where drops start, how they fall, and their
 * splashes */
#include "check.h"

#include <ninja.h>

void draw_drop(NJS_POINT3COL *p, Int n, Uint32 attr);
void draw_splash(NJS_SPRITE *sp, Int n, Uint32 attr);
void set_splash(NJS_ARGB *mat);
#define njDrawLine3D draw_drop
#define njDrawSprite3D draw_splash
#define njSetConstantMaterial set_splash
#include "b_chaos0/rain.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define DROP(i) ((struct drop_work *)CHILD(i))

static NJS_MATRIX stack[16];
static struct task_work eye, hero, boss_body;
static Float floor_y, alpha, splash_size;
static int destroyed, drops, splashes;
static NJS_POINT3 drawn_at;

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    CHECK_FLOAT(x, DROP(0)->pos.x);
    CHECK_FLOAT(y, 5.0F);
    CHECK_FLOAT(z, DROP(0)->pos.z);
    CHECK_PTR(slope, &DROP(0)->slope);
    return floor_y;
}

void task_destroy(struct task *task)
{
    CHECK((struct child *)task >= children);
    destroyed++;
}

void draw_drop(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, &drop_line);
    CHECK_INT(n, 1);
    CHECK_INT((int)attr, NJD_DRAW_NORMAL);
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drops++;
}

void set_splash(NJS_ARGB *mat)
{
    alpha = mat->a;
    CHECK_FLOAT(mat->b, -1.0F);
}

void draw_splash(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    NJS_POINT3 up = placed(0.0F, 0.0F, -1.0F);

    CHECK_PTR(sp, &chaos_spot_sprite);
    CHECK_INT(n, 0);
    CHECK_INT((int)attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    splash_size = up.y - drawn_at.y; /* it lies flat */
    splashes++;
}

static void begin(void)
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&eye, 0, sizeof eye);
    memset(&hero, 0, sizeof hero);
    memset(&boss_body, 0, sizeof boss_body);
    camera_work = &eye;
    player_work[0] = &hero;
    boss_work = &boss_body;
    eye.pos.x = 10.0F;
    eye.pos.y = 50.0F;
    eye.pos.z = 20.0F;
    floor_y = 0.0F;
    destroyed = drops = splashes = 0;
    rain_task = NULL;
}

static void drop(void)
{
    task_create(TASK_WORK, 3, rain_drop_step);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

TEST(four_drops_start_each_step_until_stopped)
{
    begin();
    chaos0_rain_stop();
    CHECK_INT(destroyed, 0);
    chaos0_rain_start();
    CHECK_INT(made, 1);
    step(3);
    CHECK_INT(made, 13);
    CHECK_PTR(children[12].task.step, rain_drop_step);
    chaos0_rain_stop();
    CHECK_INT(destroyed, 1);
    chaos0_rain_stop();
    CHECK_INT(destroyed, 1);
}

TEST(a_drop_starts_ahead_of_the_camera)
{
    static const struct {
        Float reach, arc;
        Angle camera;
        Float x, z;
    } cases[] = {{0.5F, 0.5F, 0, 0.0F, -75.0F},
                 {0.0F, 0.5F, 0, 0.0F, 0.0F},
                 {0.5F, 0.0F, 0, 64.95F, -37.5F},
                 {0.5F, 0.5F, 0x4000, -75.0F, 0.0F},
                 {0.5F, 0.5F, 0x8000, 0.0F, 75.0F}};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        rolls[0] = cases[i].reach;
        rolls[1] = cases[i].arc;
        eye.ang.y = cases[i].camera;
        drop();
        step(1);
        CHECK_AT(DROP(0)->pos, 10.0F + cases[i].x, 120.0F, 20.0F + cases[i].z);
        CHECK_FLOAT(DROP(0)->speed, -5.0F);
        CHECK_INT(drops, 0);
    }
}

TEST(a_drop_falls_splashes_and_fades)
{
    int i;

    begin();
    drop();
    step(1);
    CHECK_NEAR(DROP(0)->floor, 0.1F, 1e-6F);
    for (i = 1; i < 24; i++) {
        step(1);
        CHECK_INT(drops, i);
        CHECK_AT(drawn_at, 10.0F, 120.0F - (5.0F * (Float)i), -55.0F);
    }
    step(1);
    CHECK_INT(drops, 23);
    CHECK_INT(splashes, 0); /* it draws nothing as it lands */
    CHECK_PTR(children[0].task.draw, rain_splash_draw);
    for (i = 1; i < 30; i++) {
        step(1);
        CHECK_INT(splashes, i);
        CHECK_NEAR(alpha, 1.0F - ((Float)i / 30.0F), 1e-4F);
        CHECK_NEAR(splash_size, alpha * 0.25F, 1e-4F);
        CHECK_AT(drawn_at, 10.0F, 0.1F, -55.0F);
    }
    while (destroyed == 0) {
        CHECK(i++ < 32);
        step(1);
    }
}

TEST(a_drop_lands_on_the_floor_but_not_under_the_ground)
{
    begin();
    floor_y = 3.0F;
    drop();
    step(1);
    CHECK_NEAR(DROP(0)->floor, 3.1F, 1e-5F);
    step(23); /* 120 - 5 * 24 is the first below, at 0. 5 at 23 isn't */
    CHECK_INT(DROP(0)->mode, DROP_FALL);
    step(1);
    CHECK_NEAR(DROP(0)->pos.y, 3.1F, 1e-5F);
    begin();
    floor_y = -1000.0F;
    drop();
    step(1);
    CHECK_NEAR(DROP(0)->floor, 0.1F, 1e-6F);
}

TEST(no_drop_splashes_while_he_is_high)
{
    begin();
    boss_body.pos.y = 60.0F;
    drop();
    step(25);
    CHECK_INT(destroyed, 0);
    CHECK_INT(DROP(0)->mode, DROP_SPLASH);
    begin();
    boss_body.pos.y = 60.5F;
    drop();
    step(25);
    CHECK_INT(destroyed, 1);
    CHECK_INT(splashes, 0);
}
