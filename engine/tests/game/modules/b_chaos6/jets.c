/* modules/b_chaos6/jets.c: the forty jets of water, and the tail's glow */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos6/jets.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define JET 1

static NJS_MATRIX stack[16];
static struct task_work hero, body;
static struct chaos_form form;
static struct collision_work touch;
static int sprites, models, glows, sounds, knocks, child_steps;
static Float alpha;
static NJS_ARGB glow;
static NJS_POINT3 splash_at, model_tip, glow_at, glow_x, glow_z;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 1, step);

    task->parent = parent;
    return task;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    child_steps++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, 391);
    CHECK_INT(id + priority + volume, 0);
    sounds++;
    return 0;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    CHECK_INT(mode, PLAYER_MODE_KNOCK_BACK);
    knocks++;
}

void njFogDisable(void)
{
}

void njFogEnable(void)
{
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    CHECK_FLOAT(r, a);
    CHECK_FLOAT(g, a);
    CHECK_FLOAT(b, a);
    alpha = a;
}

void set_material(NJS_ARGB *mat)
{
    glow = *mat;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK_PTR(sprite, &jet_splash);
    CHECK_INT((int)n, 0);
    CHECK_INT((int)attr,
              (int)(NJD_SPRITE_COLOR | NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA));
    splash_at = placed(0.0F, 0.0F, 0.0F);
    sprites++;
}

void draw_tree(NJS_OBJECT *object)
{
    if (object == &tail_glow_object) {
        glow_at = placed(0.0F, 0.0F, 0.0F);
        glow_x = placed(1.0F, 0.0F, 0.0F);
        glow_z = placed(0.0F, 0.0F, 1.0F);
        glows++;
        return;
    }
    CHECK_PTR(object, &jet_object);
    model_tip = placed(7.621864F, 0.0F, 0.0F);
    models++;
}

static void begin(void)
{
    children_begin();
    roll_all(0.0F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&body, 0, sizeof body);
    body.pos.x = 100.0F;
    body.pos.y = 700.0F;
    body.pos.z = 300.0F;
    form.model_y = 5.0F;
    boss_work = &body;
    player_work[0] = &hero;
    chaos_params = &form;
    frame_step = 0;
    sprites = models = glows = sounds = knocks = child_steps = 0;
}

static void step(int child, int count)
{
    while (count-- > 0) {
        STEP_CHILD(child);
    }
}

static void begin_jets(void)
{
    begin();
    task_create(TASK_WORK, 1, chaos6_jets_step);
    STEP_CHILD(0);
}

/* ---- the forty ---------------------------------------------------------- */

TEST(they_start_round_him_at_four_heights)
{
    static const NJS_POINT3 places[4] = {{120.0F, 752.0F, 300.0F},
                                         {125.0F, 742.0F, 300.0F},
                                         {126.6F, 732.0F, 300.0F},
                                         {125.4F, 722.0F, 300.0F}};
    int i;

    begin_jets();
    CHECK_INT(made, 1 + JETS);
    for (i = 0; i < JETS; i++) {
        CHECK_AT(CHILD(JET + i)->pos, places[i % 4].x, places[i % 4].y,
                 places[i % 4].z);
        CHECK_PTR(children[JET + i].task.parent, &children[0].task);
    }
    begin();
    roll_all(0.25F);
    task_create(TASK_WORK, 1, chaos6_jets_step);
    STEP_CHILD(0);
    CHECK_INT(CHILD(JET)->ang.y, 0x4000);
    CHECK_AT(CHILD(JET)->pos, 100.0F, 752.0F, 280.0F);
}

TEST(ten_fire_every_45_steps)
{
    int round, i;

    begin_jets();
    for (round = 0; round < 4; round++) {
        step(0, 44);
        CHECK_INT(CHILD(JET + (10 * round))->mode, JET_GATHER);
        step(0, 1);
        for (i = 0; i < JETS; i++) {
            CHECK_INT(CHILD(JET + i)->mode,
                      i < 10 * (round + 1) ? JET_FIRE : JET_GATHER);
        }
    }
    for (i = 0; i < JETS; i++) {
        CHECK_INT(CHILD(JET + i)->flags, (i & 1) ? 0 : JET_AIM);
    }
    step(0, 200);
    CHECK_INT(CHILD(0)->mode, JETS_HOLD);
    CHECK_INT(child_steps, 381);
}

TEST(he_draws_them_in_and_they_end)
{
    int i;

    begin_jets();
    step(0, 10);
    CHILD(0)->flags |= JETS_END; /* before they have all fired */
    step(0, 1);
    CHECK_INT(CHILD(JET)->mode, JET_GATHER);
    step(0, 1);
    for (i = 0; i < JETS; i++) {
        CHECK_INT(CHILD(JET + i)->mode, JET_SHRINK);
    }
    step(0, 98);
    CHECK_INT(killed, 0);
    step(0, 1);
    CHECK_INT(killed, 1);
}

/* ---- one jet ------------------------------------------------------------ */

static void begin_jet(void)
{
    begin_jets();
    step(JET, 1);
    CHECK_INT(sprites, 0);
}

TEST(a_splash_gathers_and_holds)
{
    int i;

    begin_jet();
    for (i = 1; i <= 100; i++) {
        step(JET, 1);
        CHECK_INT(jet_splash_frame.texid, i / 6 < 15 ? i / 6 : 15);
        CHECK_INT(CHILD(JET)->mode, i < 90 ? JET_GATHER : JET_HOLD);
    }
    CHECK_INT(sprites, 100);
    CHECK_INT(models, 0);
    CHECK_INT(registered, 100);
    CHECK_AT(splash_at, 120.0F, 752.0F, 300.0F);
    CHECK_FLOAT(alpha, 1.0F);
}

TEST(it_shoots_out_level_and_draws_back)
{
    int count;

    begin_jet();
    CHILD(JET)->ang.y = 0x4000;
    CHILD(JET)->mode = JET_FIRE;
    step(JET, 1);
    CHECK_INT(sounds, 1);
    CHECK_INT(models, 1);
    CHECK_FLOAT(CHILD(JET)->scl.x, 0.0F);
    step(JET, 2);
    CHECK_FLOAT(CHILD(JET)->scl.x, 11.0F);
    CHECK_AT(splash_at, 120.0F, 752.0F, 289.0F);
    CHECK_AT(model_tip, 120.0F, 752.0F, 289.0F);
    CHECK_FLOAT(jet_model.r, 11.0F);
    CHECK_FLOAT(children[JET].shapes[0].center.x, 5.5F);
    CHECK_FLOAT(children[JET].shapes[0].size_y, 5.5F);
    step(JET, 100);
    CHECK_FLOAT(CHILD(JET)->scl.x, 220.0F);
    CHECK_INT(CHILD(JET)->mode, JET_HOLD);
    CHILD(JET)->mode = JET_SHRINK;
    step(JET, 39);
    CHECK_FLOAT(CHILD(JET)->scl.x, 5.5F);
    models = 0;
    step(JET, 1);
    CHECK_INT(CHILD(JET)->mode, JET_DIM);
    CHECK_INT(models, 0);
    step(JET, 30);
    CHECK_NEAR(alpha, 0.5F, 1e-4F);
    for (count = 30; killed == 0; count++) {
        step(JET, 1);
    }
    CHECK_NEAR((Float)count, 60.0F, 1.0F);
    CHECK_INT(sounds, 1);
}

TEST(an_aimed_jet_tilts_at_the_player)
{
    begin_jet();
    CHILD(JET)->mode = JET_FIRE;
    CHILD(JET)->flags |= JET_AIM;
    hero.pos.x = 120.0F + 30.0F;
    hero.pos.y = 752.0F - 50.0F;
    hero.pos.z = 300.0F + 40.0F;
    step(JET, 1);
    CHECK_INT((Uint16)CHILD(JET)->ang.z, 0xe000);
    step(JET, 2);
    /* but it doesn't turn to him */
    CHECK_AT(splash_at, 127.778F, 744.222F, 300.0F);
    CHECK_AT(model_tip, 127.778F, 744.222F, 300.0F);
}

TEST(it_knocks_the_player_back_once)
{
    begin_jet();
    children[JET].collision.hit = &touch;
    touch.kind = COLLISION_ENEMY;
    children[JET].collision.flags |= COLLISION_HIT;
    step(JET, 1);
    CHECK_INT(knocks, 0);
    touch.kind = COLLISION_PLAYER;
    children[JET].collision.flags &= ~COLLISION_HIT;
    step(JET, 1);
    CHECK_INT(knocks, 0);
    children[JET].collision.flags |= COLLISION_HIT;
    step(JET, 3);
    CHECK_INT(knocks, 1);
    CHECK_INT(CHILD(0)->flags, JETS_HIT);
}

TEST(a_jet_draws_once_a_frame)
{
    begin_jet();
    frame_step = 1;
    CHILD(JET)->flags |= JET_OUT;
    step(JET, 5);
    CHECK_INT(sprites + models, 0);
    CHECK_INT(registered, 5);
}

/* ---- the glow ----------------------------------------------------------- */

TEST(the_tail_glows_until_it_ends)
{
    int count;

    begin();
    njUnitMatrix(&chaos6_tail_matrix);
    task_create(TASK_WORK, 1, chaos6_tail_glow_start);
    step(0, 1);
    CHECK_INT(glows, 0);
    step(0, 30);
    CHECK_NEAR(glow.a, 0.5F, 1e-4F);
    CHECK_FLOAT(glow.r, 1.0F);
    CHECK_AT(glow_at, 12.0F, 0.0F, 0.0F);
    CHECK_AT(glow_x, 12.0F, 0.0F, -1.0F);
    CHECK_AT(glow_z, 12.882F, -0.471F, 0.0F);
    step(0, 100);
    CHECK_FLOAT(glow.a, 1.0F);
    chaos6_tail_glow_end();
    step(0, 1);
    CHECK_FLOAT(glow.a, 1.0F);
    step(0, 30);
    CHECK_NEAR(glow.a, 0.5F, 1e-4F);
    for (count = 30; killed == 0; count++) {
        step(0, 1);
    }
    CHECK_NEAR((Float)count, 60.0F, 1.0F);
}

TEST(a_glow_ended_early_fades_in_first)
{
    begin();
    njUnitMatrix(&chaos6_tail_matrix);
    task_create(TASK_WORK, 1, chaos6_tail_glow_start);
    step(0, 1);
    chaos6_tail_glow_end();
    step(0, 45);
    CHECK_NEAR(glow.a, 0.75F, 1e-4F);
}
