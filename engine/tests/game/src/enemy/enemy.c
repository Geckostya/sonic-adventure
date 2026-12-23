/* src/enemy/enemy.c: what the enemies share */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "enemy/enemy.c"
#undef rand

#include "fakes/xmtrx.h"

#define UNIT (RAND_MAX + 1)
#define TASKS 24
#define FAR 1.0e6F

static NJS_MATRIX stack[8];
static struct task self, tasks[TASKS], other_task;
static struct task_work work, works[TASKS], players[2], camera;
static struct lockon_target record;
static int made, room, kills, untimed;
static Bool no_memory;

void *heap_calloc(int count, int size)
{
    static struct lockon_target block;

    CHECK_INT(count * size, sizeof block);
    memset(&block, 0, sizeof block);
    return no_memory ? NULL : &block;
}

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, step == enemy_piece_step ? 2 : 3);
    if (made >= room) {
        return NULL;
    }
    memset(&tasks[made], 0, sizeof tasks[0]);
    memset(&works[made], 0, sizeof works[0]);
    tasks[made].work = &works[made];
    tasks[made].step = step;
    return &tasks[made++];
}

void task_kill(struct task *of)
{
    kills++;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 turn = (Sint16)(to - from);

    if (turn > step) {
        return from + step;
    }
    return turn < -step ? from - step : to;
}

Angle angle_distance(Angle from, Angle to)
{
    int turn = (Sint16)(to - from);

    return turn < 0 ? -turn : turn;
}

/* the world: what a probe finds */
static struct surface sides[6];
static NJS_POINT3 probed;
static int dry_probes, wet_probes;
static Bool wet;

static void probe(struct sides_query *query)
{
    probed = query->pos;
    memcpy(query->sides, sides, sizeof sides);
}

Bool ground_find_sides(struct sides_query *query)
{
    dry_probes++;
    probe(query);
    return TRUE;
}

Bool ground_find_sides_water(struct sides_query *query)
{
    wet_probes++;
    probe(query);
    return wet;
}

Float njDistanceP2PL(NJS_POINT3 *p, NJS_PLANE *pl, NJS_POINT3 *cp)
{
    return ((p->x - pl->px) * pl->vx) + ((p->y - pl->py) * pl->vy) +
           ((p->z - pl->pz) * pl->vz);
}

static Float below;
static NJS_POINT3 below_asked;

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    below_asked.x = x;
    below_asked.y = y;
    below_asked.z = z;
    return below;
}

/* what is drawn */
static int draws;
static NJS_MODEL *model_drawn;
static NJS_OBJECT *object_drawn;
static NJS_POINT3 at;
static NJS_VECTOR axes[3];
static Float material[4], shade;
static Bool in_view;
static NJS_TEXLIST *texture_now;
static NJS_TEXLIST regular;

static void draw(void)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR unit[3] = {
        {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}};
    int i;

    njCalcPoint(NULL, &zero, &at);
    for (i = 0; i < 3; i++) {
        njCalcVector(NULL, &unit[i], &axes[i]);
    }
    draws++;
}

void draw_model(NJS_MODEL *model)
{
    CHECK_INT(untimed, 1);
    model_drawn = model;
    draw();
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    object_drawn = object;
    shade = material[0];
    draw();
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    material[0] = a;
    material[1] = r;
    material[2] = g;
    material[3] = b;
}

Bool texture_set_regular(void)
{
    texture_now = &regular;
    return TRUE;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texture_now = list;
    return 1;
}

Bool draw_in_view_any_step(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(radius, 10.0F);
    return in_view;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

static NJS_POINT2 on_screen;

void njProjectScreen(NJS_MATRIX *matrix, NJS_POINT3 *point, NJS_POINT2 *out)
{
    *out = on_screen;
}

Float port_view_x(Float x)
{
    return x;
}

static struct particle puff;
static struct particle_pool pool;
static int puffs;
static Bool no_puff;

struct particle *particle_alloc(struct particle_pool *of,
                                void (*step)(struct particle *particle,
                                             struct particle_pool *of))
{
    CHECK_PTR(of, &pool);
    CHECK(step == dust_rise_step);
    puffs++;
    return no_puff ? NULL : &puff;
}

static int bounced, shaken, points;
static Bool exploding;

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_FLOAT(x, 0.0F);
    CHECK_FLOAT(y, 2.0F);
    CHECK_FLOAT(z, 0.0F);
    bounced |= 1 << player;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(power, 6);
    CHECK_INT(freq, 30);
    CHECK_INT(time, 0);
    shaken |= 1 << pad;
}

void score_add_bonus(int more)
{
    points += more;
}

Bool item_explosion_reaches(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &work.pos);
    return exploding;
}

static void setup(void)
{
    memset(&self, 0, sizeof self);
    memset(&work, 0, sizeof work);
    memset(&record, 0, sizeof record);
    memset(players, 0, sizeof players);
    memset(&camera, 0, sizeof camera);
    memset(sides, 0, sizeof sides);
    memset(material, 0, sizeof material);
    self.work = &work;
    camera_work = &camera;
    player_work[0] = &players[0];
    player_work[1] = NULL;
    sides[SIDE_ABOVE].level = FAR;
    sides[SIDE_BELOW].level = -FAR;
    dust_pool.pool = &pool;
    made = kills = untimed = draws = puffs = 0;
    dry_probes = wet_probes = bounced = shaken = points = 0;
    room = TASKS;
    random_count = random_next = 0;
    no_memory = wet = exploding = no_puff = FALSE;
    in_view = TRUE;
    frame_step = 0;
    frame_later_draws = FALSE;
    njInitMatrix(stack, 8, 0);
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.001F);
    CHECK_NEAR(point->y, y, 0.001F);
    CHECK_NEAR(point->z, z, 0.001F);
}

static void place(NJS_POINT3 *point, Float x, Float y, Float z)
{
    point->x = x;
    point->y = y;
    point->z = z;
}

TEST(an_enemys_record)
{
    struct lockon_target *made_now;

    setup();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    made_now = enemy_alloc_record(&self, &work);
    CHECK_PTR(self.motion, &made_now->motion);
    check_point(&made_now->home, 1.0F, 2.0F, 3.0F);
    check_point(&made_now->probe_offset, 0.0F, 5.0F, 0.0F);
    CHECK_FLOAT(made_now->radius, 15.0F);
    CHECK_FLOAT(made_now->top, 10.0F);
    CHECK_FLOAT(made_now->bottom, -1.0F);
    CHECK_FLOAT(made_now->step_down, 50.0F);
    CHECK_FLOAT(made_now->floor_bounce, 0.9F);
    CHECK_FLOAT(made_now->friction, 0.8F);
    CHECK_FLOAT(made_now->unk_c4, 0.1F);
    CHECK_FLOAT(made_now->wall_bounce, 0.7F);
    CHECK_INT(made_now->wall_turn, 0x400);
    CHECK_INT(made_now->sight_angle, NJM_DEG_ANG(80));
    CHECK_FLOAT(made_now->sight_distance, 22500.0F);
    CHECK_FLOAT(made_now->near_distance, 1225.0F);
    CHECK_INT(made_now->turn_speed, 0x100);
    CHECK_INT(made_now->flags, ENEMY_NO_LEDGE | ENEMY_UNK_400);
    CHECK_INT(kills, 0);
    enemy_end(&self, &work, made_now);
    CHECK_INT(kills, 0);
    no_memory = TRUE;
    CHECK_PTR(enemy_alloc_record(&self, &work), NULL);
    CHECK_INT(kills, 1);
}

/* what the enemy sees of a player at angle degrees from its heading */
static int sees(Float distance, Float degrees, Float up)
{
    Angle ang = (Angle)(degrees * 65536.0F / 360.0F);

    work.ang.y = 0x3000;
    place(&work.pos, 10.0F, 20.0F, 30.0F);
    /* heading 0 is x, and a quarter turn is -z */
    place(&players[0].pos, 10.0F + (distance * njCos(work.ang.y + ang)),
          20.0F + up, 30.0F - (distance * njSin(work.ang.y + ang)));
    record.sight_distance = 100.0F * 100.0F;
    record.near_distance = 10.0F * 10.0F;
    record.sight_angle = NJM_DEG_ANG(45);
    return enemy_sees_player(&work, &record);
}

TEST(what_an_enemy_sees)
{
    setup();
    CHECK_INT(sees(50.0F, 0.0F, 0.0F), 1);
    CHECK_INT(sees(99.0F, 0.0F, 0.0F), 1);
    CHECK_INT(sees(101.0F, 0.0F, 0.0F), 0);
    CHECK_INT(sees(80.0F, 0.0F, 61.0F), 0);
    CHECK_INT(sees(80.0F, 0.0F, -59.0F), 1);
    CHECK_INT(sees(50.0F, 44.0F, 0.0F), 1);
    CHECK_INT(sees(50.0F, -44.0F, 0.0F), 1);
    CHECK_INT(sees(50.0F, 46.0F, 0.0F), 0);
    CHECK_INT(sees(50.0F, -46.0F, 0.0F), 0);
    CHECK_INT(sees(50.0F, 44.7F, 0.0F), 1);
    CHECK_INT(sees(50.0F, -44.7F, 0.0F), 1);
    CHECK_INT(sees(9.0F, 180.0F, 0.0F), 1);
    CHECK_INT(sees(11.0F, 180.0F, 0.0F), 0);
    /* player 1 as well */
    player_work[1] = &players[0];
    player_work[0] = NULL;
    CHECK_INT(sees(50.0F, 0.0F, 0.0F), 1);
    player_work[0] = &players[1];
    place(&players[1].pos, FAR, 0.0F, 0.0F);
    CHECK_INT(sees(50.0F, 0.0F, 0.0F), 1);
    player_work[1] = NULL;
    CHECK_INT(sees(50.0F, 0.0F, 0.0F), 0);
}

/* each at its very edge */
TEST(where_an_enemys_sight_ends)
{
    int away;

    setup();
    sees(50.0F, 0.0F, 0.0F); /* sets how far it sees */
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    work.ang.y = 0;
    place(&players[0].pos, 60.0F, 80.0F, 0.0F);
    CHECK_INT(enemy_sees_player(&work, &record), 0);
    place(&players[0].pos, -10.0F, 0.0F, 0.0F);
    CHECK_INT(enemy_sees_player(&work, &record), 0);
    place(&players[0].pos, 50.0F, 0.0F, -20.0F);
    away = (int)(atan2f(50.0F, -20.0F) * ANGLE_PER_RADIAN) - 0x4000;
    record.sight_angle = away;
    CHECK_INT(enemy_sees_player(&work, &record), 0);
    record.sight_angle = away + 1;
    CHECK_INT(enemy_sees_player(&work, &record), 1);
    /* two players, no more */
    player_work[0] = NULL;
    player_work[2] = &players[0];
    CHECK_INT(enemy_sees_player(&work, &record), 0);
    player_work[2] = NULL;
}

TEST(the_probe_turns_with_the_enemy)
{
    setup();
    place(&work.pos, 10.0F, 20.0F, 30.0F);
    place(&record.probe_offset, 1.0F, 5.0F, 2.0F);
    njTranslate(NULL, 99.0F, 0.0F, 0.0F);
    enemy_collide(&work, &record);
    check_point(&probed, 11.0F, 25.0F, 32.0F);
    CHECK_INT(dry_probes, 1);
    CHECK_INT(_stack_size_, 1);
    /* about y, then x, then z */
    work.ang.x = work.ang.y = work.ang.z = 0x4000;
    enemy_collide(&work, &record);
    /* y: 2 5 -1; x: 2 1 5; z: -1 2 5 */
    check_point(&probed, 9.0F, 22.0F, 35.0F);
    record.flags = ENEMY_WATER;
    wet = TRUE;
    enemy_collide(&work, &record);
    CHECK_INT(wet_probes, 1);
    CHECK_INT(record.flags, ENEMY_WATER | ENEMY_ON_WATER);
    wet = FALSE;
    enemy_collide(&work, &record);
    CHECK_INT(record.flags, ENEMY_WATER);
    record.flags = ENEMY_ON_WATER;
    enemy_collide(&work, &record);
    CHECK_INT(record.flags, ENEMY_ON_WATER);
    CHECK_INT(dry_probes, 3);
}

TEST(a_ceiling)
{
    setup();
    work.pos.y = 20.0F;
    record.top = 10.0F;
    record.probe_offset.y = 5.0F;
    record.motion.speed.y = 3.0F;
    sides[SIDE_ABOVE].level = 35.0F;
    record.flags = ENEMY_UNDER_CEILING;
    enemy_collide(&work, &record);
    CHECK_FLOAT(work.pos.y, 20.0F);
    CHECK_FLOAT(record.motion.speed.y, 3.0F);
    CHECK_INT(record.flags, 0);
    sides[SIDE_ABOVE].level = 25.0F;
    enemy_collide(&work, &record);
    CHECK_FLOAT(work.pos.y, 17.0F);
    CHECK_FLOAT(record.motion.speed.y, 0.0F);
    CHECK_INT(record.flags, ENEMY_UNDER_CEILING);
}

TEST(a_floor)
{
    setup();
    work.pos.y = 20.0F;
    record.bottom = -1.0F;
    record.floor_bounce = 0.5F;
    record.friction = 0.25F;
    place(&record.motion.speed, 8.0F, -4.0F, 16.0F);
    sides[SIDE_BELOW].found = TRUE;
    sides[SIDE_BELOW].level = 19.0F;
    sides[SIDE_BELOW].ang_x = 0x1000;
    sides[SIDE_BELOW].ang_z = -0x40;
    record.flags = ENEMY_ON_GROUND | ENEMY_NO_LEDGE;
    enemy_collide(&work, &record);
    CHECK_FLOAT(work.pos.y, 20.0F);
    CHECK_FLOAT(record.motion.speed.y, -4.0F);
    CHECK_INT(record.flags, ENEMY_NO_LEDGE);
    sides[SIDE_BELOW].level = 21.0F;
    enemy_collide(&work, &record);
    CHECK_NEAR(work.pos.y, 20.6F, 0.0001F);
    check_point(&record.motion.speed, 2.0F, 2.0F, 4.0F);
    CHECK_INT(record.flags, ENEMY_ON_GROUND);
    CHECK_INT(work.ang.x, 0);
    CHECK_INT(work.ang.z, 0);
    record.flags = ENEMY_TILT;
    enemy_collide(&work, &record);
    CHECK_INT(work.ang.x, 0x80);
    CHECK_INT(work.ang.z, -0x40);
    sides[SIDE_BELOW].ang_z = 0x1000;
    enemy_collide(&work, &record);
    CHECK_INT(work.ang.z, 0x40);
    CHECK_INT(draws, 0);
}

TEST(a_ledge)
{
    setup();
    work.pos.y = 20.0F;
    record.bottom = -1.0F;
    record.step_down = 5.0F;
    place(&record.last_pos, 1.0F, 2.0F, 3.0F);
    place(&record.motion.speed, 10.0F, 20.0F, 30.0F);
    sides[SIDE_BELOW].found = TRUE;
    sides[SIDE_BELOW].level = 14.0F; /* just within a step down */
    record.flags = ENEMY_KEEP_ON_LEDGE;
    enemy_collide(&work, &record);
    CHECK_FLOAT(work.pos.y, 20.0F);
    CHECK_INT(record.flags, ENEMY_KEEP_ON_LEDGE);
    sides[SIDE_BELOW].level = 13.0F;
    record.flags = 0;
    enemy_collide(&work, &record);
    CHECK_FLOAT(work.pos.y, 20.0F);
    record.flags = ENEMY_KEEP_ON_LEDGE | ENEMY_NO_LEDGE;
    enemy_collide(&work, &record);
    CHECK_FLOAT(work.pos.y, 20.0F);
    CHECK_FLOAT(record.motion.speed.x, 10.0F);
    record.flags = ENEMY_KEEP_ON_LEDGE;
    enemy_collide(&work, &record);
    check_point(&work.pos, -3.0F, 2.0F, -9.0F);
    check_point(&record.motion.speed, 0.0F, 0.0F, 0.0F);
    CHECK_INT(record.flags,
              ENEMY_KEEP_ON_LEDGE | ENEMY_ON_GROUND | ENEMY_NO_LEDGE);
    /* no floor is a ledge, however high its level */
    record.flags = ENEMY_KEEP_ON_LEDGE;
    sides[SIDE_BELOW].found = FALSE;
    sides[SIDE_BELOW].level = 0.0F;
    enemy_collide(&work, &record);
    check_point(&work.pos, 1.0F, 2.0F, 3.0F);
}

TEST(a_shadow)
{
    setup();
    place(&work.pos, 1.0F, 111.0F, 3.0F);
    work.ang.y = 0x4000;
    record.bottom = -1.0F;
    record.flags = ENEMY_SHADOW;
    record.shadow_size = 8.0F;
    record.shadow_ratio = 0.25F;
    sides[SIDE_BELOW].level = 10.0F; /* 100 below: a quarter as wide */
    enemy_collide(&work, &record);
    CHECK_INT(draws, 1);
    CHECK_PTR(object_drawn, shadow_object);
    CHECK_PTR(texture_now, &regular);
    CHECK_FLOAT(shade, -0.05F);
    CHECK_FLOAT(material[0], 0.0F);
    check_point(&at, 1.0F, 10.2F, 3.0F);
    check_point(&axes[0], 0.0F, 0.0F, -2.0F);
    check_point(&axes[1], 0.0F, 2.0F, 0.0F);
    check_point(&axes[2], 2.0F, 0.0F, 0.0F);
    CHECK_INT(_stack_size_, 1);
    sides[SIDE_BELOW].ang_x = 0x4000;
    sides[SIDE_BELOW].ang_z = 0x4000;
    work.ang.y = 0;
    enemy_collide(&work, &record);
    /* about x, then z */
    check_point(&axes[1], 0.0F, 0.0F, 2.0F);
    check_point(&axes[0], 0.0F, 2.0F, 0.0F);
    frame_step = 1;
    enemy_collide(&work, &record);
#ifdef SA_US
    CHECK_INT(draws, 2);
#else
    CHECK_INT(draws, 3);
#endif
}

/* push the enemy by a wall on side, whose level is 10 on axis */
static void wall(int side, Float nx, Float nz, Float level)
{
    setup();
    place(&work.pos, 20.0F, 5.0F, 20.0F);
    record.radius = 12.0F;
    record.wall_bounce = 0.75F;
    record.wall_turn = 0x400;
    sides[side].found = TRUE;
    sides[side].level = level;
    sides[side].normal.x = nx;
    sides[side].normal.z = nz;
}

TEST(the_walls)
{
    wall(SIDE_MINUS_X, 1.0F, 0.0F, 10.0F);
    record.motion.speed.x = -4.0F;
    record.motion.speed.z = 1.0F;
    enemy_collide(&work, &record);
    check_point(&work.pos, 20.7F, 5.0F, 20.0F);
    CHECK_INT(record.flags, ENEMY_ON_WALL);
    /* -4 bounced by 1.5 of itself */
    check_point(&record.motion.speed, 2.0F, 0.0F, 1.0F);
    /* normal x speed: y = 6 * ... -> turns by its side */
    CHECK_INT(work.ang.y, 0x400);
    wall(SIDE_MINUS_X, 1.0F, 0.0F, 10.0F);
    record.motion.speed.x = -4.0F;
    record.motion.speed.z = -1.0F;
    enemy_collide(&work, &record);
    CHECK_INT(work.ang.y, -0x400);
    wall(SIDE_PLUS_X, -1.0F, 0.0F, 30.0F);
    record.motion.speed.x = 4.0F;
    enemy_collide(&work, &record);
    check_point(&work.pos, 19.3F, 5.0F, 20.0F);
    check_point(&record.motion.speed, -2.0F, 0.0F, 0.0F);
    CHECK_INT(work.ang.y, 0x400);
    wall(SIDE_MINUS_Z, 0.0F, 1.0F, 10.0F);
    record.motion.speed.z = -4.0F;
    enemy_collide(&work, &record);
    check_point(&work.pos, 20.0F, 5.0F, 20.7F);
    check_point(&record.motion.speed, 0.0F, 0.0F, 2.0F);
    wall(SIDE_PLUS_Z, 0.0F, -1.0F, 30.0F);
    record.motion.speed.z = 4.0F;
    enemy_collide(&work, &record);
    check_point(&work.pos, 20.0F, 5.0F, 19.3F);
    check_point(&record.motion.speed, 0.0F, 0.0F, -2.0F);
}

TEST(walls_that_do_nothing)
{
    /* out of reach */
    wall(SIDE_MINUS_X, 1.0F, 0.0F, 8.0F);
    record.flags = ENEMY_ON_WALL;
    enemy_collide(&work, &record);
    check_point(&work.pos, 20.0F, 5.0F, 20.0F);
    CHECK_INT(record.flags, 0);
    /* not found */
    wall(SIDE_MINUS_X, 1.0F, 0.0F, 10.0F);
    sides[SIDE_MINUS_X].found = FALSE;
    enemy_collide(&work, &record);
    CHECK_INT(record.flags, 0);
    /* 60 degrees askew */
    wall(SIDE_MINUS_X, 0.5F, 0.8660254F, 10.0F);
    enemy_collide(&work, &record);
    CHECK_INT(record.flags, 0);
    wall(SIDE_MINUS_X, 0.6F, -0.8F, 10.0F);
    enemy_collide(&work, &record);
    CHECK_INT(record.flags, ENEMY_ON_WALL);
    /* the wall is 6 off: 6 deep */
    check_point(&work.pos, 20.0F + (2.1F * 0.6F), 5.0F, 20.0F - (2.1F * 0.8F));
    /* moving away: pushed, not bounced */
    wall(SIDE_MINUS_X, 1.0F, 0.0F, 10.0F);
    record.motion.speed.x = 4.0F;
    enemy_collide(&work, &record);
    CHECK_FLOAT(record.motion.speed.x, 4.0F);
    CHECK_FLOAT(work.pos.x, 20.7F);
    CHECK_INT(work.ang.y, 0);
}

TEST(a_leaning_wall_pushes_level)
{
    wall(SIDE_MINUS_X, 0.8F, 0.0F, 10.0F);
    sides[SIDE_MINUS_X].normal.y = 0.6F;
    record.motion.speed.y = -5.0F;
    enemy_collide(&work, &record);
    CHECK_NEAR(work.pos.x, 20.0F + (4.0F * 0.35F * 0.8F), 0.001F);
    CHECK_FLOAT(work.pos.y, 5.0F);
    check_point(&record.motion.speed, 3.6F, -5.0F + 2.7F, 0.0F);
}

TEST(positions)
{
    setup();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    enemy_set_home(&work, &record);
    check_point(&record.home, 1.0F, 2.0F, 3.0F);
    work.pos.x = 5.0F;
    enemy_save_pos(&work, &record);
    check_point(&record.last_pos, 5.0F, 2.0F, 3.0F);
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    enemy_restore_pos(&work, &record);
    check_point(&work.pos, 5.0F, 2.0F, 3.0F);
}

TEST(distances)
{
    setup();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    place(&record.target, 3.0F, 5.0F, 9.0F);
    place(&record.home, 2.0F, 4.0F, 5.0F);
    place(&players[0].pos, 5.0F, 10.0F, 11.0F);
    CHECK_FLOAT(enemy_target_distance(&work, &record), 7.0F);
    CHECK_FLOAT(enemy_target_distance2(&work, &record), 49.0F);
    CHECK_FLOAT(enemy_home_distance(&work, &record), 3.0F);
    CHECK_FLOAT(enemy_home_distance2(&work, &record), 9.0F);
    CHECK_FLOAT(enemy_player_distance2(&work, 0), 144.0F);
}

TEST(headings)
{
    setup();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    place(&record.target, 1.0F, 50.0F, -7.0F); /* a quarter turn */
    place(&record.home, -9.0F, 0.0F, 3.0F); /* half a turn */
    place(&players[0].pos, 11.0F, 0.0F, 3.0F); /* none */
    record.turn_speed = 0x100;
    work.ang.y = 0x1000;
    CHECK_NEAR(enemy_aim_at_target(&work, &record), 0x3000, 1);
    CHECK_INT(work.ang.y, 0x1000);
    CHECK_NEAR((Uint16)record.aim_y, 0x4000, 1);
    CHECK_NEAR(enemy_turn_to_target(&work, &record), 0x3000, 1);
    CHECK_INT(work.ang.y, 0x1100);
    CHECK_NEAR(enemy_aim_at_home(&work, &record), 0x6f00, 1);
    CHECK_NEAR((Uint16)record.aim_y, 0x8000, 1);
    CHECK_NEAR(enemy_turn_home(&work, &record), 0x6f00, 1);
    CHECK_INT(work.ang.y, 0x1200);
    CHECK_NEAR(enemy_aim_at_player(&work, &record, 0), 0x1200, 1);
    CHECK_NEAR(record.aim_y, 0, 1);
    CHECK_NEAR(enemy_turn_to_player(&work, &record, 0), 0x1200, 1);
    CHECK_INT(work.ang.y, 0x1100);
    CHECK_NEAR(enemy_turn_from_player(&work, &record, 0), 0x1100, 1);
    CHECK_NEAR(record.aim_y, 0x8000, 1);
    CHECK_INT(work.ang.y, 0x1200);
}

TEST(headings_between_the_axes)
{
    setup();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    place(&record.target, 11.0F, 50.0F, 13.0F);
    record.home = players[0].pos = record.target;
    enemy_aim_at_target(&work, &record);
    CHECK_NEAR(record.aim_y, -0x2000, 1);
    record.aim_y = 0;
    enemy_aim_at_home(&work, &record);
    CHECK_NEAR(record.aim_y, -0x2000, 1);
    record.aim_y = 0;
    enemy_aim_at_player(&work, &record, 0);
    CHECK_NEAR(record.aim_y, -0x2000, 1);
}

static int shown(Float x, Float y)
{
    on_screen.x = x;
    on_screen.y = y;
    return enemy_on_screen(&work.pos);
}

TEST(on_the_screen)
{
    setup();
    CHECK_INT(shown(320.0F, 200.0F), 1);
    CHECK_INT(shown(0.0F, 0.0F), 1);
    CHECK_INT(shown(640.0F, 400.0F), 1);
    CHECK_INT(shown(-1.0F, 200.0F), 0);
    CHECK_INT(shown(641.0F, 200.0F), 0);
    CHECK_INT(shown(320.0F, -1.0F), 0);
    CHECK_INT(shown(320.0F, 401.0F), 0);
}

TEST(a_target_near_the_player)
{
    setup();
    place(&players[0].pos, 100.0F, 200.0F, 300.0F);
    njTranslate(NULL, 99.0F, 0.0F, 0.0F);
    enemy_target_near_player(&work, &record, 0, 0);
    check_point(&record.target, 140.0F, 200.0F, 280.0F);
    enemy_target_near_player(&work, &record, 0, 1);
    check_point(&record.target, 120.0F, 200.0F, 260.0F);
    enemy_target_near_player(&work, &record, 0, 2);
    check_point(&record.target, 80.0F, 200.0F, 260.0F);
    camera.ang.y = 0x4000;
    njPushMatrix(NULL);
    enemy_target_near_player(&work, &record, 0, 3);
    CHECK_INT(_stack_size_, 2);
    njPopMatrix(1);
    check_point(&record.target, 80.0F, 200.0F, 340.0F);
    CHECK_INT(_stack_size_, 1);
}

static NJS_MODEL models[3];

static void break_up(int count)
{
    NJS_MODEL *list[4] = {NULL};
    static NJS_TEXLIST texlist;
    int i;

    for (i = 0; i < count; i++) {
        list[i] = &models[i];
    }
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    work.ang.x = 1;
    work.ang.y = 2;
    work.ang.z = 3;
    enemy_break(&work, list, &texlist);
    if (count != 0 && made != 0) {
        CHECK_PTR(VARS(&works[0])->texlist, &texlist);
    }
}

TEST(an_enemy_breaks)
{
    setup();
    random_count = 5;
    randoms[0] = UNIT / 4;
    randoms[1] = UNIT / 2;
    randoms[2] = UNIT - UNIT / 4;
    randoms[3] = 0;
    randoms[4] = UNIT / 2;
    break_up(0);
    CHECK_INT(made, 0);
    break_up(3);
    CHECK_INT(made, 3);
    check_point(&works[1].pos, 1.0F, 2.0F, 3.0F);
    check_point(&SPEED(&works[1]), -0.5F, 1.9F, 0.5F);
    CHECK_INT(works[1].ang.x, 1);
    CHECK_INT(works[1].ang.y, 2);
    CHECK_INT(works[1].ang.z, 3);
    CHECK_INT(works[0].tick, 0);
    CHECK_INT(works[2].tick, 2);
    CHECK_PTR(VARS(&works[2])->model, &models[2]);
    CHECK_INT(VARS(&works[1])->spin, 1820); /* 10 degrees */
    CHECK_INT(SPIN_Z(&works[1]), 0);
    setup();
    room = 1;
    break_up(3);
    CHECK_INT(made, 1);
}

TEST(how_pieces_spin)
{
    static NJS_MODEL many[12];
    NJS_MODEL *list[13] = {NULL};
    int i;

    setup();
    random_count = 5;
    randoms[3] = UNIT / 4;
    randoms[4] = UNIT - UNIT / 4;
    for (i = 0; i < 12; i++) {
        list[i] = &many[i];
    }
    enemy_break(&work, list, &regular);
    CHECK_INT(made, 12);
    CHECK_INT(VARS(&works[0])->spin, 910); /* 5 degrees each way */
    CHECK_INT(SPIN_Z(&works[0]), -910);
    CHECK_INT(works[9].tick, 9);
    CHECK_INT(works[10].tick, 0);
    CHECK_INT(works[11].tick, 1);
    setup();
    random_count = 5;
    enemy_scatter_debris(&work, 1);
    CHECK_INT(VARS(&works[0])->spin, (int)(62.5F * ANGLE_PER_DEGREE));
    CHECK_INT(SPIN_Z(&works[0]), (int)(87.5F * ANGLE_PER_DEGREE));
}

TEST(a_piece_falls)
{
    struct task *piece = &tasks[0];
    int i;

    setup();
    models[0].center.x = 1.0F;
    break_up(1);
    works[0].ang.x = works[0].ang.y = works[0].ang.z = 0;
    place(&SPEED(&works[0]), 1.0F, 0.0F, 2.0F);
    VARS(&works[0])->spin = 0;
    SPIN_Z(&works[0]) = 0x4000;
    below = -FAR;
    piece->step(piece);
    CHECK_INT(works[0].mode, PIECE_FALL);
    CHECK_INT(draws, 0);
#ifdef SA_US
    CHECK_PTR(piece->draw, enemy_piece_draw_paused);
#else
    CHECK_PTR(piece->draw, NULL);
#endif
    piece->step(piece);
    CHECK_INT(draws, 1);
    CHECK_PTR(model_drawn, &models[0]);
    CHECK_PTR(texture_now, VARS(&works[0])->texlist);
    check_point(&works[0].pos, 2.0F, 1.94F, 5.0F);
    CHECK_INT(works[0].ang.z, 0x4000);
    /* a quarter turn about its center, a unit along x */
    check_point(&at, 2.0F, 0.94F, 5.0F);
    CHECK_INT(TASK_TIMER(&works[0]), 2);
    CHECK_INT(untimed, 0);
    CHECK_INT(_stack_size_, 1);
    /* 1, 3, 5, 7, 9: one in three */
    CHECK_INT(puffs, 0);
    piece->step(piece);
    CHECK_INT(puffs, 1);
    for (i = 3; works[0].mode == PIECE_FALL; i++) {
        CHECK(i < 80);
        piece->step(piece);
    }
    CHECK_INT(i, 62); /* 61 steps */
    CHECK_INT(TASK_TIMER(&works[0]), 0x100);
    CHECK_INT(draws, 61);
    CHECK_INT(kills, 0);
    piece->step(piece);
    CHECK_INT(kills, 1);
    CHECK_INT(TASK_TIMER(&works[0]), 0xff);
    CHECK_PTR(VARS(&works[0])->model, NULL);
    CHECK_PTR(VARS(&works[0])->texlist, NULL);
}

TEST(a_piece_bounces)
{
    struct task_work *piece = &works[0];

    setup();
    memset(piece, 0, sizeof *piece);
    place(&piece->pos, 1.0F, 2.0F, 3.0F);
    SPEED(piece).y = -0.94F;
    piece->tick = 9;
    below = 2.5F;
    VARS(piece)->spin = 5;
    SPIN_Z(piece) = 7;
    enemy_piece_move(piece);
    CHECK_INT(piece->tick, 10);
    CHECK_NEAR(SPEED(piece).y, -1.0F, 0.0001F);
    CHECK_NEAR(piece->pos.y, 1.0F, 0.0001F);
    CHECK_INT(piece->ang.x, 5);
    CHECK_INT(piece->ang.y, 5);
    CHECK_INT(piece->ang.z, 7);
    below = 0.5F;
    enemy_piece_move(piece);
    check_point(&below_asked, 1.0F, 5.0F, 3.0F);
    CHECK_INT(piece->tick, 0);
    CHECK_NEAR(SPEED(piece).y, 0.848F, 0.0001F);
    /* rising, or too far off, it doesn't */
    piece->tick = 10;
    piece->pos.y = 0.5F;
    enemy_piece_move(piece);
    CHECK_NEAR(SPEED(piece).y, 0.788F, 0.0001F);
    piece->tick = 10;
    SPEED(piece).y = -1.0F;
    piece->pos.y = 1.5F;
    enemy_piece_move(piece);
    CHECK_NEAR(SPEED(piece).y, -1.06F, 0.0001F);
}

TEST(a_pieces_dust)
{
    setup();
    memset(&works[0], 0, sizeof works[0]);
    place(&works[0].pos, 1.0F, 2.0F, 3.0F);
    random_count = 2;
    randoms[0] = UNIT / 2;
    randoms[1] = UNIT / 4;
    enemy_piece_dust(&works[0]);
    check_point(&puff.pos, 1.0F, 2.0F, 3.0F);
    CHECK_NEAR(puff.scale, 0.015F, 0.0001F);
    CHECK_FLOAT(puff.time, 3.0F);
    CHECK_NEAR(puff.ang, 0x4000, 1);
    no_puff = TRUE;
    enemy_piece_dust(&works[0]);
    CHECK_INT(random_next, 2);
}

TEST(when_a_piece_draws)
{
    struct task_work *piece = &works[0];

    setup();
    memset(piece, 0, sizeof *piece);
    memset(&models[1], 0, sizeof models[1]);
    models[1].center.y = 1.0F;
    VARS(piece)->model = &models[1];
    piece->ang.x = piece->ang.y = piece->ang.z = 0x4000;
    enemy_piece_draw(piece);
    /* about y, then x, then z: y goes to z */
    check_point(&at, 0.0F, 0.0F, -1.0F);
    check_point(&axes[1], 0.0F, 0.0F, 1.0F);
    check_point(&axes[2], 0.0F, 1.0F, 0.0F);
    enemy_debris_draw(piece);
    CHECK_INT(draws, 2);
    CHECK_PTR(texture_now, &regular);
    check_point(&at, 0.0F, 0.0F, 0.0F);
    check_point(&axes[1], 0.0F, 0.0F, 0.9F);
    check_point(&axes[2], 0.0F, 0.3F, 0.0F);
    CHECK_INT(_stack_size_, 1);
    in_view = FALSE;
    enemy_piece_draw(piece);
    enemy_debris_draw(piece);
    CHECK_INT(untimed, 0);
    in_view = TRUE;
    frame_step = 1;
    enemy_piece_draw(piece);
    enemy_debris_draw(piece);
    CHECK_INT(draws, 2);
    frame_later_draws = TRUE;
    enemy_piece_draw(piece);
    enemy_debris_draw(piece);
    CHECK_INT(draws, 4);
#ifdef SA_US
    tasks[0].work = piece;
    enemy_piece_draw_paused(&tasks[0]);
    enemy_debris_draw_paused(&tasks[0]);
    CHECK_INT(draws, 6);
#endif
}

TEST(debris_scatters)
{
    int i;

    setup();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    work.ang.y = 6;
    random_count = 5;
    randoms[0] = UNIT / 4;
    randoms[1] = UNIT / 2;
    randoms[2] = UNIT - UNIT / 4;
    randoms[3] = 0;
    randoms[4] = UNIT / 2;
    enemy_scatter_debris(&work, 4);
    CHECK_INT(made, 4);
    check_point(&works[3].pos, 1.0F, 2.0F, 3.0F);
    check_point(&SPEED(&works[3]), -0.75F, 1.6F, 0.75F);
    CHECK_INT(works[3].ang.y, 6);
    CHECK_INT(VARS(&works[3])->spin, 9102);
    CHECK_INT(SPIN_Z(&works[3]), 13653);
    tasks[3].step(&tasks[3]);
    CHECK_INT(works[3].mode, PIECE_FALL);
    CHECK_PTR(VARS(&works[3])->model, &enemy_debris_model);
    CHECK_INT(draws, 0);
    tasks[3].step(&tasks[3]);
    check_point(&works[3].pos, 0.25F, 3.51F, 3.75F);
    CHECK_INT(works[3].ang.x, 0x200);
    CHECK_INT(works[3].ang.y, 6 + 0x1000);
    CHECK_INT(works[3].ang.z, 0x700);
    CHECK_PTR(model_drawn, &enemy_debris_model);
    for (i = 1; kills == 0; i++) {
        CHECK(i < 130);
        tasks[3].step(&tasks[3]);
    }
    CHECK_INT(i, 121);
    CHECK_INT(draws, 120);
    CHECK_PTR(VARS(&works[3])->model, NULL);
    enemy_scatter_debris(&work, 0);
    CHECK_INT(made, 4);
    room = 5;
    enemy_scatter_debris(&work, 3);
    CHECK_INT(made, 5);
}

TEST(a_scale_springs)
{
    setup();
    work.scl.y = 1.5F;
    record.scale_speed = 0.1F;
    enemy_spring_scale(&work, &record);
    CHECK_NEAR(record.scale_speed, 0.08F - 0.16F, 0.0001F);
    CHECK_NEAR(work.scl.y, 1.42F, 0.0001F);
    CHECK_NEAR(work.scl.x, 0.58F, 0.0001F);
    record.scale_speed = 5.0F;
    enemy_spring_scale(&work, &record);
    CHECK_FLOAT(work.scl.y, 1.7F);
    CHECK_NEAR(work.scl.x, 0.3F, 0.0001F);
    record.scale_speed = -5.0F;
    enemy_spring_scale(&work, &record);
    CHECK_FLOAT(work.scl.y, 0.3F);
    CHECK_NEAR(work.scl.x, 1.7F, 0.0001F);
}

/* the characters that bounce off an enemy, curled up in the air */
TEST(a_player_bounces)
{
    int character;

    for (character = 0; character < 8; character++) {
        Bool jumps = character == CHARACTER_SONIC ||
                     character == CHARACTER_TAILS ||
                     character == CHARACTER_KNUCKLES;

        setup();
        player_work[1] = &players[1];
        players[1].flags = PLAYER_BALL;
        PLAYER_VARS(&players[1])->character = character;
        enemy_bounce_player(1);
        CHECK_INT(bounced, jumps ? 2 : 0);
        CHECK_INT(shaken, bounced);
    }
    setup();
    players[0].flags = PLAYER_BALL | PLAYER_ON_GROUND;
    enemy_bounce_player(0);
    players[0].flags = 0;
    enemy_bounce_player(0);
    enemy_bounce_player(1);
    CHECK_INT(bounced, 0);
    players[0].flags = PLAYER_BALL;
    enemy_bounce_player(0);
    CHECK_INT(bounced, 1);
}

static struct collision_work own, hit;
static struct collision_shape shapes[2];

static Bool struck(int kind, int shape, struct task_work *by)
{
    memset(&own, 0, sizeof own);
    memset(&hit, 0, sizeof hit);
    memset(shapes, 0, sizeof shapes);
    shapes[1].flags = SHAPE_THROWS_ENEMIES;
    own.hit = &hit;
    own.hit_shape = shape;
    hit.kind = kind;
    hit.shapes = shapes;
    hit.count = 2;
    hit.owner = &other_task;
    other_task.work = by;
    work.collision = &own;
    work.flags = COLLISION_DAMAGED;
    record.flags = ENEMY_UNK_400 | ENEMY_SHADOW;
    record.scale_speed = 0.0F;
    bounced = points = 0;
    players[0].flags = players[1].flags = PLAYER_BALL;
    return enemy_take_hit(&work, &record);
}

TEST(an_enemy_is_hit)
{
    setup();
    player_work[1] = &players[1];
    CHECK_INT(struck(COLLISION_PLAYER, 0, &players[0]), TRUE);
    CHECK_INT(record.flags, LOCKON_HIT | ENEMY_SHADOW);
    CHECK_FLOAT(record.scale_speed, 0.35F);
    CHECK_INT(points, 10);
    CHECK_INT(bounced, 1);
    CHECK_FLOAT(record.motion.speed.y, 0.0F);
    CHECK_INT(struck(COLLISION_ATTACK, 0, &players[1]), TRUE);
    CHECK_INT(bounced, 2);
    CHECK_INT(points, 10);
    /* a shape that throws it */
    CHECK_INT(struck(COLLISION_PLAYER, 1, &players[0]), TRUE);
    CHECK_INT(record.flags,
              LOCKON_HIT | ENEMY_THROWN | ENEMY_UNK_400 | ENEMY_SHADOW);
    CHECK_FLOAT(record.motion.speed.y, 0.7F);
    CHECK_INT(bounced, 0);
    /* another kind of record */
    CHECK_INT(struck(COLLISION_WALL, 0, &players[0]), TRUE);
    CHECK_INT(record.flags, ENEMY_UNK_400 | ENEMY_SHADOW);
    CHECK_FLOAT(record.scale_speed, 0.35F);
    CHECK_INT(points, 0);
    work.flags = ~COLLISION_DAMAGED;
    record.scale_speed = 0.0F;
    CHECK_INT(enemy_take_hit(&work, &record), FALSE);
    exploding = TRUE;
    CHECK_INT(enemy_take_hit(&work, &record), TRUE);
    CHECK_FLOAT(record.scale_speed, 0.0F);
}
