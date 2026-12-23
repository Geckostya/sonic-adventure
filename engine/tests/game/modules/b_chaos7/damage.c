/* modules/b_chaos7/damage.c: the bursts, drops, mist and ripples as he is
 * hurt */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos7/damage.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_MODEL model;
static NJS_MATERIAL material;
static struct task_work hero, body;
static int draws, fogs, texture;
static Float size;
static NJS_ARGB color;
static NJS_POINT3 at, side;
static NJS_SPRITE *drawn;

void njFogDisable(void)
{
    fogs--;
}

void njFogEnable(void)
{
    fogs++;
}

void set_material(NJS_ARGB *mat)
{
    color = *mat;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_INT((int)n, 0);
    CHECK((attr & NJD_SPRITE_SCALE) != 0);
    CHECK_INT(fogs, -1);
    CHECK_FLOAT(sp->sx, sp->sy);
    drawn = sp;
    size = sp->sx;
    texture = sp == &burst_sprite  ? burst_frame.texid
              : sp == &drop_sprite ? drop_frame.texid
                                   : mist_frame.texid;
    at = placed(0.0F, 0.0F, 0.0F);
    draws++;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &ray_ripple_object);
    CHECK_INT(fogs, -1);
    texture = (int)material.attr_texId;
    at = placed(0.0F, 0.0F, 0.0F);
    side = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

static void begin(void (*start)(struct task *task))
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&body, 0, sizeof body);
    player_work[0] = &hero;
    boss_work = &body;
    body.pos.x = 1000.0F;
    body.pos.y = 70.0F;
    body.pos.z = hero.pos.z = 500.0F;
    model.mats = &material;
    ray_ripple_object.model = &model;
    frame_step = 0;
    draws = fogs = 0;
    task_create(TASK_WORK, 1, start);
    CHILD(0)->pos.x = 10.0F;
    CHILD(0)->pos.y = 20.0F;
    CHILD(0)->pos.z = 30.0F;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static int until_killed(void)
{
    int count = 0;

    while (killed == 0) {
        STEP_CHILD(0);
        CHECK(++count < 400);
    }
    return count;
}

TEST(a_burst_plays_sixteen_textures)
{
    begin(damage_burst_start);
    step(1);
    CHECK_INT(draws, 0);
    step(1);
    CHECK_PTR(drawn, &burst_sprite);
    CHECK_INT(texture, 0);
    CHECK_AT(at, 10.0F, 20.0F, 30.0F);
    CHECK_FLOAT(color.r, 1.0F);
    step(30);
    CHECK_INT(texture, 10);
    CHECK_NEAR((Float)until_killed(), 17.0F, 1.0F);
    CHECK_INT(texture, 15);
    CHECK_INT(fogs, 0);
    begin(damage_burst_start);
    frame_step = 1;
    step(5);
    CHECK_INT(draws, 0);
}

TEST(a_drop_falls_and_leaves_splashes)
{
    begin(chaos7_damage_drop_start);
    children[0].motion.speed.x = 1.0F;
    children[0].motion.speed.y = 2.0F;
    step(1);
    CHECK_FLOAT(CHILD(0)->scl.x, 1.0F);
    step(3);
    CHECK_INT(made, 1);
    CHECK_AT(at, 13.0F, 26.0F - (6.0F * 0.02722F), 30.0F);
    CHECK_INT(texture, 16);
    CHECK_FLOAT(size, 1.0F);
    step(1);
    CHECK_INT(made, 2);
    CHECK(children[1].task.step == damage_splash_start);
    CHECK_AT(CHILD(1)->pos, 13.0F, 26.0F - (6.0F * 0.02722F), 30.0F);
    CHECK_FLOAT(CHILD(1)->scl.x, 1.0F);
    no_tasks = TRUE;
    CHECK_NEAR((Float)until_killed(), 176.0F, 1.0F);
    CHECK_INT(made, 2);
    CHECK_INT(fogs, 0);
}

TEST(a_drop_draws_at_a_random_size)
{
    begin(chaos7_damage_drop_start);
    roll_all(0.0F);
    step(1);
    CHECK_FLOAT(CHILD(0)->scl.x, 0.5F);
    frame_step = 1;
    step(3);
    CHECK_INT(draws, 0);
}

TEST(a_splash_plays_eight_textures)
{
    int i;

    begin(damage_splash_start);
    CHILD(0)->scl.x = 0.7F;
    step(1);
    for (i = 1; i < 32; i++) {
        step(1);
        CHECK_INT(texture, 16 + (i / 4));
        CHECK_FLOAT(size, 0.7F);
    }
    CHECK_INT(killed, 0);
    step(1);
    CHECK_INT(killed, 1);
    CHECK_INT(draws, 31);
}

TEST(bursts_come_every_nine_steps)
{
    begin(chaos7_damage_bursts_step);
    BURSTS(CHILD(0))->count = 3;
    BURSTS(CHILD(0))->spread = 100.0F;
    CHILD(0)->scl.x = 2.0F;
    step(1);
    CHECK_INT(made, 2);
    CHECK(children[1].task.step == damage_burst_start);
    CHECK_FLOAT(CHILD(1)->scl.x, 20.0F);
    step(8);
    CHECK_INT(made, 2);
    step(1);
    CHECK_INT(made, 3);
    step(9);
    CHECK_INT(made, 4);
    CHECK_INT(killed, 0);
    step(1);
    CHECK_INT(killed, 1);
    begin(chaos7_damage_bursts_step);
    BURSTS(CHILD(0))->count = 1;
    no_tasks = TRUE;
    step(2);
    CHECK_INT(killed, 1);
}

TEST(a_burst_lands_round_the_task)
{
    begin(chaos7_damage_bursts_step);
    BURSTS(CHILD(0))->count = 9;
    BURSTS(CHILD(0))->spread = 100.0F;
    roll_all(0.0F);
    step(1);
    CHECK_AT(CHILD(1)->pos, 60.0F, 20.0F, 30.0F);
    BURSTS(CHILD(0))->wait = 0;
    roll_all(0.5F);
    rolls[0] = rolls[1] = 0.25F; /* a quarter turn about z */
    rolls[2] = 0.0F; /* and none about y */
    step(1);
    CHECK_AT(CHILD(2)->pos, 10.0F, 95.0F, 30.0F);
    BURSTS(CHILD(0))->wait = 0;
    roll_all(0.5F);
    rolls[0] = 0.0F;
    rolls[1] = rolls[2] = 0.25F;
    step(1);
    CHECK_AT(CHILD(3)->pos, 10.0F, 20.0F, -45.0F);
}

static void begin_mist(void)
{
    begin(chaos7_mist_start);
    mist_strength = 1.0F;
}

TEST(mist_starts_between_him_and_the_player)
{
    begin_mist();
    step(1);
    CHECK_NEAR(CHILD(0)->pos.x, 1000.0F - 575.0F, 0.1F);
    CHECK_FLOAT(CHILD(0)->pos.y, 187.5F);
    CHECK_NEAR(CHILD(0)->pos.z, 0.0F, 0.1F);
    CHECK_NEAR(children[0].motion.speed.z, 1.25F, 1e-3F);
    CHECK_FLOAT(CHILD(0)->scl.x, 1.875F);
    CHECK_INT(CHILD(0)->ang.y, 48);
    begin_mist();
    rolls[0] = 0.49F; /* the other side */
    step(1);
    CHECK_NEAR(CHILD(0)->pos.z, 1000.0F, 0.1F);
    CHECK_NEAR(children[0].motion.speed.z, -1.25F, 1e-3F);
    begin_mist();
    hero.pos.x = 1000.0F;
    hero.pos.z = 9000.0F;
    step(1);
    CHECK_NEAR(CHILD(0)->pos.z, 500.0F + 575.0F, 0.2F);
    CHECK_NEAR(CHILD(0)->pos.x, 1000.0F - 500.0F, 0.2F);
}

TEST(mist_brightens_and_dims)
{
    int count;

    begin_mist();
    step(2);
    CHECK_PTR(drawn, &mist_sprite);
    CHECK_INT(texture, 25);
    CHECK_FLOAT(size, 1.875F);
    CHECK_NEAR(at.z, 1.25F, 0.1F);
    CHECK_FLOAT(color.r, 0.0F); /* set back after the draw */
    CHECK_NEAR(mist_color.r, 0.3F * njSin(48), 1e-4F);
    step(340);
    CHECK_NEAR(mist_color.g, 0.3F, 1e-3F);
    CHECK_FLOAT(mist_color.a, 0.0F);
    for (count = 342; children[0].task.step != chaos7_mist_start; count++) {
        step(1);
        CHECK(count < 800);
    }
    CHECK_INT(count, 684);
    CHECK_INT(draws, 682);
    step(1);
    CHECK_INT(CHILD(0)->ang.x, 0);
    frame_step = 1;
    step(1);
    CHECK_INT(draws, 682);
}

TEST(all_mist_fades_out_and_in)
{
    int count;

    begin_mist();
    step(1);
    chaos7_mist_on = 0;
    chaos7_mist_fade(NULL);
    CHECK_NEAR(mist_strength, 29.0F / 30.0F, 1e-4F);
    for (count = 1; mist_strength > 0.0F; count++) {
        chaos7_mist_fade(NULL);
        CHECK(count < 60);
    }
    CHECK_NEAR((Float)count, 30.0F, 1.0F);
    CHECK_FLOAT(mist_strength, 0.0F);
    step(1);
    CHECK_INT(draws, 0);
    chaos7_mist_on = 1;
    chaos7_mist_fade(NULL);
    CHECK_NEAR(mist_strength, 1.0F / 30.0F, 1e-4F);
    for (count = 0; count < 40; count++) {
        chaos7_mist_fade(NULL);
    }
    CHECK_FLOAT(mist_strength, 1.0F);
}

TEST(a_ripple_plays_three_times_before_him)
{
    begin(chaos7_damage_ripple_start);
    step(2);
    CHECK_INT(texture, 19);
    CHECK_AT(at, 160.0F, 20.0F, 30.0F);
    CHECK_AT(side, 162.0F, 20.0F, 30.0F);
    body.ang.y = 0x4000;
    step(30);
    CHECK_INT(texture, 29);
    CHECK_AT(at, 10.0F, 20.0F, 180.0F);
    CHECK_NEAR((Float)until_killed(), (3.0F * 48.0F) - 31.0F, 3.0F);
    CHECK_INT(fogs, 0);
    begin(chaos7_damage_ripple_start);
    frame_step = 1;
    step(3);
    CHECK_INT(draws, 0);
}
