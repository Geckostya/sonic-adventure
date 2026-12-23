/* modules/b_e101_r/missile.c: E-101 mkII's missiles: their coast, their
 * launch, how they home, what bursts them, and how they blink */
#include "check.h"

#include <ninja.h>

void draw_white(NJS_OBJECT *object, NJS_MOTION *motion, Float frame);
#define njDrawMotion draw_white
#include "b_e101_r/missile.c"

#include "system/frame.h"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#define OWN_SOUND_AT_FOR
#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"
#include "modules/b_chaos0/reckon.h"

static NJS_MATRIX stack[16];
static struct player hero_state;
static struct lockon_target target;
static struct task lockon;
static struct collision_work toucher;
static Uint8 models[1];
static NJS_POINT3 puff_at, drawn_at, nose_at, side_at;
static NJS_VECTOR puff_speed;
static int bombs, puffs, flights, plain, white, shadows;

#define MISSILE ((struct missile *)children[0].task.extra)

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_state;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(work, task->work);
    task->motion = &target.motion;
    return &target;
}

void lockon_release(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    say("release;");
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    CHECK_FLOAT(scale, 0.5F);
    bombs++;
}

void dust_create_glow(struct dust_params *params)
{
    puff_at = params->pos;
    puff_speed = params->speed;
    puffs++;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)id;
    (void)priority;
    (void)volume;
    CHECK_FLOAT(x, CHILD(0)->pos.x);
    CHECK_FLOAT(y, CHILD(0)->pos.y);
    CHECK_FLOAT(z, CHILD(0)->pos.z);
    say("sound %x;", se);
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int steps)
{
    (void)id;
    (void)y;
    (void)z;
    CHECK_INT(se, 0x1ff);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_FLOAT(x, CHILD(0)->pos.x);
    CHECK_INT(steps, 4);
    flights++;
    return 0;
}

Float shadow_draw(struct task_work *work, Float scale)
{
    CHECK_PTR(work, CHILD(0));
    CHECK_FLOAT(scale, 1.0F);
    shadows++;
    return 12.5F;
}

static void draw(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    CHECK_PTR(object, models + 0x9a1c);
    CHECK_PTR(motion, models + 0x2c2a4);
    CHECK_FLOAT(frame, MISSILE->frame);
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    nose_at = placed(0.0F, 0.0F, 1.0F);
    side_at = placed(1.0F, 0.0F, 0.0F);
}

void draw_white(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    draw(object, motion, frame);
    white++;
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    draw(object, motion, frame);
    plain++;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* let go at the world's middle at (x, y, z) a step, toward player 0, 1000
 * along x and as high */
static void begin(Float x, Float y, Float z)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR speed;

    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&target, 0, sizeof target);
    memset(&toucher, 0, sizeof toucher);
    frame_step = 0;
    e101_r_models = models;
    hero_state.consts.center_y = 5.0F;
    hero.pos.x = 1000.0F;
    hero.pos.y = -5.0F;
    e101_mk2_missiles_reset();
    bombs = puffs = flights = plain = white = shadows = 0;
    speed.x = x;
    speed.y = y;
    speed.z = z;
    e101_mk2_missile_create(&pos, &speed, 0x8000);
}

/* and past its coast and its launch, with no speed */
static void begin_homing(void)
{
    begin(0.0F, 0.0F, 0.0F);
    step(50 + 18);
    CHECK_PTR(children[0].task.step, missile_home);
    puffs = flights = plain = white = shadows = registered = 0;
}

/* ---- its start ---------------------------------------------------------- */

TEST(it_turns_from_the_boss)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

    begin(0.0F, 0.0F, 0.0F);
    CHECK_INT(CHILD(0)->ang.y, 0);
    e101_mk2_missile_create(&pos, &pos, 0x1000);
    CHECK_INT(CHILD(1)->ang.y, 0x7000);
    CHECK_AT(CHILD(1)->pos, 1.0F, 2.0F, 3.0F);
    CHECK_INT(e101_mk2_missiles_flying, 2);
    CHECK_INT(children[1].collision.kind, COLLISION_ENEMY);
    CHECK_FLOAT(MISSILE->floor_y, -9999.0F);
    no_tasks = TRUE;
    e101_mk2_missile_create(&pos, &pos, 0);
    CHECK_INT(e101_mk2_missiles_flying, 2);
}

TEST(its_end_is_counted_once)
{
    begin(0.0F, 0.0F, 0.0F);
    e101_mk2_missiles_flying = 5;
    children[0].task.destructor(&children[0].task);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(e101_mk2_missiles_flying, 4);
    begin(0.0F, 0.0F, 0.0F);
    e101_mk2_missiles_explode();
    children[0].task.destructor(&children[0].task);
    CHECK_INT(e101_mk2_missiles_flying, -1);
}

/* ---- its coast and its launch ------------------------------------------- */

TEST(it_coasts_and_slows)
{
    begin(1.0F, 2.0F, -1.0F);
    step(1);
    CHECK_AT(CHILD(0)->pos, 1.0F, 2.0F, -1.0F);
    step(1);
    CHECK_AT(CHILD(0)->pos, 1.9F, 3.8F, -1.9F);
    step(47);
    CHECK_PTR(children[0].task.step, missile_coast);
    CHECK_AT(CHILD(0)->pos, 9.943F, 19.885F, -9.943F);
    CHECK_INT(flights, 0);
    CHECK_INT(CHILD(0)->ang.z, 0);
    step(1);
    CHECK_PTR(children[0].task.step, missile_launch);
    CHECK_INT(registered, 50);
    CHECK_INT(plain, 50);
    CHECK_FLOAT(MISSILE->frame, 0.0F);
}

TEST(it_opens_and_starts_to_spin)
{
    begin(0.0F, 0.0F, 0.0F);
    step(50);
    MISSILE->speed.x = 1.0F;
    step(1);
    CHECK_FLOAT(MISSILE->frame, 0.5F);
    CHECK_INT(MISSILE->spin, 87);
    CHECK_INT(CHILD(0)->ang.z, 87);
    CHECK_AT(CHILD(0)->pos, 1.0F, 0.0F, 0.0F);
    CHECK_FLOAT(MISSILE->speed.x, 0.9F);
    step(1);
    CHECK_INT(MISSILE->spin, 169);
    CHECK_INT(CHILD(0)->ang.z, 256);
    step(15);
    CHECK_FLOAT(MISSILE->frame, 8.5F);
    CHECK_PTR(children[0].task.step, missile_launch);
    step(1);
    CHECK_FLOAT(MISSILE->frame, 9.0F);
    CHECK_PTR(children[0].task.step, missile_home);
    CHECK_INT(flights, 18);
    CHECK_INT(puffs, 0);
    step(100);
    CHECK_FLOAT(MISSILE->frame, 9.0F);
    CHECK_NEAR(MISSILE->spin, NJM_DEG_ANG(8) - 16,
               2.0F); /* as near as it gets */
}

/* ---- its homing --------------------------------------------------------- */

TEST(it_homes_at_up_to_two_a_step)
{
    begin_homing();
    step(1);
    CHECK_AT(CHILD(0)->pos, 0.2F, 0.0F, 0.0F);
    step(9);
    CHECK_AT(CHILD(0)->pos, 11.0F, 0.0F, 0.0F);
    step(10);
    CHECK_AT(CHILD(0)->pos, 31.0F, 0.0F, 0.0F);
    CHECK_INT(CHILD(0)->ang.x, 0);
    CHECK_INT(puffs, 20);
    CHECK_AT(puff_speed, -2.0F, 0.0F, 0.0F);
    CHECK_AT(puff_at, 29.0F, 0.0F, 0.0F);
    CHECK_INT(registered, 20);
    CHECK_INT(flights, 20);
}

TEST(it_turns_five_degrees_a_step_at_most)
{
    static const struct {
        Float z;
        int turn;
    } cases[] = {
        {1000.0F, -910}, {-1000.0F, 910}, {20.0F, -209}, {-20.0F, 209}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_homing();
        hero.pos.z = cases[i].z;
        step(1);
        CHECK_NEAR((Sint16)CHILD(0)->ang.y, cases[i].turn, 2.0F);
        CHECK((CHILD(0)->pos.z > 0.0F) == (cases[i].z > 0.0F));
    }
}

TEST(it_climbs_by_a_share_of_the_height_left)
{
    begin_homing();
    hero.pos.y = 95.0F;
    step(1);
    CHECK_NEAR(MISSILE->speed.y, 0.3F, 1e-4F);
    CHECK_NEAR(CHILD(0)->ang.x, -10250, 5.0F);
    begin_homing();
    hero.pos.y = -105.0F;
    step(1);
    CHECK_NEAR(MISSILE->speed.y, -0.3F, 1e-4F);
    CHECK_NEAR(CHILD(0)->ang.x, 10250, 5.0F);
    begin_homing();
    hero.pos.y = 995.0F;
    MISSILE->speed.y = 0.5F;
    missile_climb(&children[0].task);
    CHECK_FLOAT(MISSILE->speed.y, 1.0F);
    hero.pos.y = -2005.0F;
    missile_climb(&children[0].task);
    CHECK_FLOAT(MISSILE->speed.y, -1.0F);
}

TEST(it_never_passes_player_0s_middle)
{
    static const struct {
        Float height, speed, after;
    } cases[] = {{0.5F, 0.9F, 0.5F},      {-0.5F, -0.9F, -0.5F},
                 {0.5F, -0.9F, -0.8958F}, {0.09F, 0.1F, 0.07F},
                 {-0.09F, 0.1F, 0.07F},   {0.05F, 0.1F, 0.05F}};
    int i;

    for (i = 0; i < 6; i++) {
        begin_homing();
        hero.pos.y = -5.0F + cases[i].height;
        MISSILE->speed.y = cases[i].speed;
        missile_climb(&children[0].task);
        CHECK_NEAR(MISSILE->speed.y, cases[i].after, 1e-4F);
    }
}

/* ---- its burst ---------------------------------------------------------- */

TEST(some_things_burst_it_in_any_state)
{
    static const struct {
        const char *log;
        int damaged, locked, kind; /* -1 for no touch, -2 for one of nothing */
        Bool down;
    } cases[] = {{"", 0, 1, -1, FALSE},
                 {"release;sound 203;", 0, 0, -1, TRUE},
                 {"release;sound 203;", 1, 1, -1, FALSE},
                 {"", 1, 0, -1, FALSE},
                 {"sound 203;", 0, 0, COLLISION_PLAYER, FALSE},
                 {"", 0, 0, COLLISION_ENEMY, FALSE},
                 {"", 0, 0, COLLISION_ATTACK, FALSE},
                 {"", 0, 0, -2, FALSE}};
    static const int steps[] = {0, 55, 68};
    int i, j;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 3; j++) {
            begin(0.0F, 0.0F, 0.0F);
            step(steps[j]);
            target.lockon = cases[i].locked ? &lockon : NULL;
            if (cases[i].damaged) {
                CHILD(0)->flags |= COLLISION_DAMAGED;
            }
            if (cases[i].down) {
                e101_mk2_missiles_explode();
            }
            if (cases[i].kind != -1) {
                children[0].collision.flags |= COLLISION_HIT;
                children[0].collision.hit =
                    cases[i].kind == -2 ? NULL : &toucher;
                toucher.kind = (Uint8)cases[i].kind;
            }
            step(1);
            CHECK_LOG(cases[i].log);
            CHECK_INT(killed, cases[i].log[0] != 0);
            CHECK_INT(bombs, killed);
            CHECK_INT(registered, steps[j] + 1); /* it still moves on */
        }
    }
}

TEST(it_blinks_then_glows_then_bursts)
{
    int life;

    begin_homing();
    for (life = 249; life > 0; life--) {
        plain = white = 0;
        step(1);
        CHECK_INT(MISSILE->life, life);
        CHECK_INT(white, life < 5 || (life < 24 && (life & 2)));
        CHECK_INT(plain, !white);
        CHECK_INT(killed, 0);
    }
    step(1);
    CHECK_INT(killed, 1);
    CHECK_LOG("sound 203;");
}

/* ---- its drawing -------------------------------------------------------- */

TEST(it_draws_nose_first_and_rolled)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin(0.0F, 0.0F, 0.0F);
        CHILD(0)->pos.y = 7.0F;
        CHILD(0)->ang.z = 0x4000;
        MISSILE->flashing = i;
        children[0].task.draw(&children[0].task);
        CHECK_INT(white, i);
        CHECK_INT(plain, !i);
        CHECK_AT(drawn_at, 0.0F, 7.0F, 0.0F);
        CHECK_AT(nose_at, 1.0F, 7.0F, 0.0F);
        CHECK_AT(side_at, 0.0F, 8.0F, 0.0F);
        CHILD(0)->ang.x = -0x4000;
        children[0].task.draw(&children[0].task);
        CHECK_AT(nose_at, 0.0F, 8.0F, 0.0F);
        CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
    }
    frame_step = 1;
    children[0].task.draw(&children[0].task);
    CHECK_INT(white, 2);
    CHECK_INT(shadows, 3); /* its shadow draws each step */
    CHECK_FLOAT(MISSILE->floor_y, 12.5F);
}
