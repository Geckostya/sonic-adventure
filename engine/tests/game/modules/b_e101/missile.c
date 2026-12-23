/* modules/b_e101/missile.c: E-101's homing missiles: how they steer, climb
 * and speed up, what bursts them, and how they blink */
#include "check.h"

#include <ninja.h>

#include "b_e101/missile.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#define OWN_SOUND_AT_FOR
#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct player hero_state;
static struct lockon_target targets[2];
static struct task lockon, other_lockon, shot;
static struct task *shot_lockon;
static struct collision_work toucher, source;
static Bool walled;
static NJS_POINT3 bomb_at, puff_at, drawn_at, tail_at;
static NJS_VECTOR puff_speed;
static int bombs, puffs, flights, plain, white, shadows;

#define MISSILE_0 MISSILE(&children[0].task)

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_state;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(work, task->work);
    task->motion = &targets[made - 1].motion;
    return &targets[made - 1];
}

void lockon_release(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    say("release;");
}

struct task *lockon_of_shot(struct task *task)
{
    CHECK_PTR(task, &shot);
    return shot_lockon;
}

Bool e100_push_from_walls(NJS_POINT3 *pos, Float margin, Float *floor,
                          NJS_VECTOR *push)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    CHECK_FLOAT(margin, 2.0F);
    CHECK_PTR(floor, NULL);
    CHECK(push != NULL);
    return walled;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(scale, 0.5F);
    bomb_at = *pos;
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
    CHECK_FLOAT(x, bomb_at.x);
    CHECK_FLOAT(y, bomb_at.y);
    CHECK_FLOAT(z, bomb_at.z);
    say("sound %d;", se);
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int steps)
{
    (void)id;
    (void)y;
    (void)z;
    CHECK_INT(se, 154);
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

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &e101_texlist);
    return 0;
}

static void draw(NJS_OBJECT *object)
{
    CHECK_PTR(object, &e101_missile_object);
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    tail_at = placed(0.0F, 0.0F, 1.0F);
}

void njDrawObject(NJS_OBJECT *object)
{
    draw(object);
    white++;
}

void njEasyDrawObject(NJS_OBJECT *object)
{
    draw(object);
    plain++;
}

/* fired from the world's middle toward player 0, 1000 along x and as high */
static void begin(void)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR dir = {-1.0F, 0.0F, 0.0F};

    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(targets, 0, sizeof targets);
    memset(&toucher, 0, sizeof toucher);
    hero_state.consts.center_y = 5.0F;
    hero.pos.x = 1000.0F;
    hero.pos.y = -5.0F;
    e101_missile_count = 0;
    walled = FALSE;
    shot_lockon = NULL;
    bombs = puffs = flights = plain = white = shadows = 0;
    e101_missile_create(&pos, &dir, &source);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* ---- its start ---------------------------------------------------------- */

TEST(it_heads_back_along_its_way)
{
    static const struct {
        NJS_VECTOR dir;
        int ang;
    } cases[] = {{{-1.0F, 3.0F, 0.0F}, -0x8000},
                 {{1.0F, 0.0F, 0.0F}, 0},
                 {{0.0F, 0.0F, 2.0F}, -0x4000},
                 {{0.0F, 0.0F, -2.0F}, 0x4000}};
    int i;

    for (i = 0; i < 4; i++) {
        NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
        NJS_VECTOR dir = cases[i].dir;

        begin();
        e101_missile_create(&pos, &dir, &source);
        CHECK_INT(e101_missile_count, 2);
        CHECK_AT(CHILD(1)->pos, 1.0F, 2.0F, 3.0F);
        CHECK_NEAR(CHILD(1)->ang.y, cases[i].ang, 1.0F);
        CHECK_INT(children[1].collision.kind, COLLISION_ENEMY);
        CHECK_INT(children[1].collision.count, 1);
        CHECK_AT(MISSILE(&children[1].task)->speed, 0.0F, 0.0F, 0.0F);
        CHECK_INT(MISSILE(&children[1].task)->life, 420);
        CHECK_INT(MISSILE(&children[1].task)->flashing, FALSE);
        CHECK_FLOAT(MISSILE(&children[1].task)->floor_y, -9999.0F);
        CHECK_PTR(MISSILE(&children[1].task)->source, &source);
    }
}

TEST(without_a_task_none_flies)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};

    begin();
    no_tasks = TRUE;
    e101_missile_create(&pos, &pos, &source);
    CHECK_INT(e101_missile_count, 1);
}

TEST(its_end_is_counted_once)
{
    begin();
    e101_missile_count = 5;
    children[0].task.destructor(&children[0].task);
    CHECK_INT(e101_missile_count, 4);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(e101_missile_count, 4);
    begin();
    e101_missile_count = -1;
    children[0].task.destructor(&children[0].task);
    CHECK_INT(e101_missile_count, -1);
    begin();
    e101_missile_count = 0;
    children[0].task.destructor(&children[0].task);
    CHECK_INT(e101_missile_count, 0);
}

/* ---- its flight --------------------------------------------------------- */

TEST(it_speeds_up_to_one_a_step)
{
    begin();
    step(1);
    CHECK_AT(CHILD(0)->pos, 0.4F, 0.0F, 0.0F);
    step(1);
    CHECK_AT(CHILD(0)->pos, 1.2F, 0.0F, 0.0F);
    step(1);
    CHECK_AT(CHILD(0)->pos, 2.2F, 0.0F, 0.0F);
    step(10);
    CHECK_AT(CHILD(0)->pos, 12.2F, 0.0F, 0.0F);
    CHECK_INT(CHILD(0)->ang.x, 0x4000); /* level */
    CHECK_INT(registered, 13);
    CHECK_INT(flights, 13);
    CHECK_INT(puffs, 13);
    CHECK_INT(shadows, 13);
    CHECK_FLOAT(MISSILE_0->floor_y, 12.5F);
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
        begin();
        hero.pos.z = cases[i].z;
        step(1);
        CHECK_NEAR((Sint16)(CHILD(0)->ang.y + 0x8000), cases[i].turn, 2.0F);
        CHECK((CHILD(0)->pos.z > 0.0F) == (cases[i].z > 0.0F));
    }
    begin();
    hero.pos.x = 0.0F;
    hero.pos.z = 1000.0F;
    step(18);
    CHECK_NEAR((Sint16)(CHILD(0)->ang.y + 0x8000), -16380, 2.0F);
}

TEST(it_climbs_faster_than_it_dives)
{
    begin();
    hero.pos.y = 95.0F;
    step(1);
    CHECK_NEAR(MISSILE_0->speed.y, 0.03F, 1e-5F);
    CHECK_NEAR(CHILD(0)->ang.x, 0x4000 - 781, 2.0F);
    step(1);
    CHECK_NEAR(MISSILE_0->speed.y, 0.06F, 1e-5F);
    hero.pos.y = -105.0F;
    step(1);
    CHECK_NEAR(MISSILE_0->speed.y, 0.04F * 0.8322F, 5e-3F);
    begin();
    hero.pos.y = -105.0F;
    step(1);
    CHECK_NEAR(MISSILE_0->speed.y, -0.02F, 1e-5F);
    CHECK_NEAR(CHILD(0)->ang.x, 0x4000 + 521, 2.0F);
}

TEST(it_levels_out_at_player_0s_middle)
{
    begin();
    hero.pos.y = -5.0F + 0.09F;
    MISSILE_0->speed.y = 0.5F;
    step(1);
    CHECK_NEAR(MISSILE_0->speed.y, 0.35F, 1e-5F);
    begin();
    hero.pos.y = -5.0F - 0.09F;
    MISSILE_0->speed.y = 0.5F;
    step(1);
    CHECK_NEAR(MISSILE_0->speed.y, 0.35F, 1e-5F);
}

TEST(its_climb_has_limits)
{
    begin();
    hero.pos.y = 1000.0F;
    MISSILE_0->speed.y = 30.0F;
    e101_missile_climb(&children[0].task);
    CHECK_FLOAT(MISSILE_0->speed.y, 2.0F);
    MISSILE_0->speed.y = -30.0F;
    e101_missile_climb(&children[0].task);
    CHECK_FLOAT(MISSILE_0->speed.y, -1.5F);
}

TEST(its_exhaust_goes_behind_it)
{
    begin();
    step(5);
    CHECK_AT(puff_speed, -2.0F, 0.0F, 0.0F);
    CHECK_AT(puff_at, CHILD(0)->pos.x - 2.0F, 0.0F, 0.0F);
    begin();
    CHILD(0)->ang.y = 0x4000;
    hero.pos.x = 0.0F;
    hero.pos.z = 1000.0F;
    step(1);
    CHECK_AT(puff_speed, 0.0F, 0.0F, -2.0F);
}

/* ---- its burst ---------------------------------------------------------- */

TEST(some_things_burst_it)
{
    static const struct {
        const char *name, *log;
        int damaged, locked, kind, shot; /* -1 for no touch, 1 for its lock */
        Bool wall, down, by_source;
    } cases[] = {
        {"nothing", "", 0, 1, -1, 0, FALSE, FALSE, FALSE},
        {"the boss is down", "release;sound 158;", 0, 0, -1, 0, FALSE, TRUE,
         FALSE},
        {"a hurt while locked", "release;sound 158;", 1, 1, -1, 0, FALSE, FALSE,
         FALSE},
        {"a hurt alone", "", 1, 0, -1, 0, FALSE, FALSE, FALSE},
        {"a wall", "sound 158;", 0, 0, -1, 0, TRUE, FALSE, FALSE},
        {"a player", "sound 158;", 0, 0, COLLISION_PLAYER, 0, FALSE, FALSE,
         FALSE},
        {"an enemy", "sound 158;", 0, 0, COLLISION_ENEMY, 0, FALSE, FALSE,
         FALSE},
        {"its launcher", "", 0, 0, COLLISION_ENEMY, 0, FALSE, FALSE, TRUE},
        {"a shot at it", "sound 158;", 0, 1, COLLISION_ATTACK, 1, FALSE, FALSE,
         FALSE},
        {"a shot at another", "", 0, 1, COLLISION_ATTACK, 2, FALSE, FALSE,
         FALSE},
        {"a shot at nothing", "", 0, 0, COLLISION_ATTACK, 0, FALSE, FALSE,
         FALSE}};
    int i;

    for (i = 0; i < 11; i++) {
        begin();
        targets[0].lockon = cases[i].locked ? &lockon : NULL;
        if (cases[i].damaged) {
            CHILD(0)->flags |= COLLISION_DAMAGED;
        }
        shot_lockon = cases[i].shot == 1   ? &lockon
                      : cases[i].shot == 2 ? &other_lockon
                                           : NULL;
        walled = cases[i].wall;
        if (cases[i].down) {
            e101_missile_count = -1;
        }
        if (cases[i].kind >= 0) {
            children[0].collision.flags |= COLLISION_HIT;
            children[0].collision.hit = cases[i].by_source ? &source : &toucher;
            toucher.kind = (Uint8)cases[i].kind;
            toucher.owner = &shot;
        }
        step(1);
        CHECK_LOG(cases[i].log);
        CHECK_INT(killed, cases[i].log[0] != 0);
        CHECK_INT(bombs, killed);
        CHECK_AT(CHILD(0)->pos, 0.4F, 0.0F, 0.0F); /* it still flies on */
        CHECK_INT(plain, 1);
    }
}

TEST(it_blinks_then_glows_then_bursts)
{
    int life;

    begin();
    for (life = 419; life > 0; life--) {
        plain = white = 0;
        step(1);
        CHECK_INT(MISSILE_0->life, life);
        CHECK_INT(white, life < 5 || (life < 24 && (life & 2)));
        CHECK_INT(plain, !white);
        CHECK_INT(killed, 0);
    }
    step(1);
    CHECK_INT(killed, 1);
    CHECK_INT(bombs, 1);
    CHECK_LOG("sound 158;");
}

/* ---- its drawing -------------------------------------------------------- */

TEST(it_draws_nose_first)
{
    begin();
    step(3);
    CHECK_AT(drawn_at, CHILD(0)->pos.x, 0.0F, 0.0F);
    CHECK_AT(tail_at, CHILD(0)->pos.x - 1.0F, 0.0F, 0.0F);
    MISSILE_0->flashing = TRUE;
    CHILD(0)->ang.y = 0x4000;
    children[0].task.draw(&children[0].task);
    CHECK_INT(white, 1);
    CHECK_AT(tail_at, CHILD(0)->pos.x, 0.0F, -1.0F);
}
