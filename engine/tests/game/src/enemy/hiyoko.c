/* src/enemy/hiyoko.c: the big chick, and the bombs it lays */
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
#include "enemy/hiyoko.c"
#undef rand

#include "src/enemy/enemies.h"

/* the count of bombs, as it's printed */
static int count_at, count_shown, count_digits;

void njPrintD(Int loc, Int val, Int digit)
{
    count_at = loc;
    count_shown = val;
    count_digits = digit;
}

static void start(void)
{
    world_setup();
    hiyoko_step(&self);
}

static void step(void)
{
    draws = registers = 0;
    hiyoko_step(&self);
}

/* a hiyoko past its first step, and one bomb past its own, at the origin
 * with no sway and no turn to make */
static struct task *bomb;
static struct task_work *egg;
static struct lockon_target *fuse;

static void start_bomb(void)
{
    start();
    bomb = task_create_child(TASK_WORK, hiyoko_bomb_step, &self);
    bomb->step(bomb);
    egg = bomb->work;
    fuse = LOCKON_TARGET(bomb);
    SWAY(fuse) = 0;
    SWAY_SPEED(fuse) = 0;
}

static void step_bomb(void)
{
    draws = registers = 0;
    hiyoko_bomb_step(bomb);
}

TEST(a_hiyoko_starts)
{
    world_setup();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    work.ang.x = work.ang.y = work.ang.z = 4;
    work.scl.x = 9.0F;
    VARS(&work)->bombs = 3;
    work.submode = 9;
    hiyoko_step(&self);
    CHECK_INT(work.submode, 0);
    CHECK_INT(collision.kind, COLLISION_ENEMY);
    CHECK_INT(collision.count, 2);
    CHECK_INT(work.mode, HIYOKO_WANDER);
    CHECK_INT(VARS(&work)->bombs, 0);
    CHECK_INT(work.ang.x, 0);
    CHECK_INT(work.ang.y, 4);
    CHECK_INT(work.ang.z, 0);
    check_point(&work.scl, 1.0F, 1.0F, 0.0F);
    check_point(&record->home, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(record->sight_distance, 1440000.0F);
    CHECK_FLOAT(record->near_distance, 1600.0F);
    CHECK_FLOAT(record->motion.speed.x, 1.6F);
    CHECK_INT(record->turn_speed, 0x120);
}

TEST(a_hiyoko_wanders)
{
    start();
    step();
    check_point(&work.pos, 1.6F, 2.0F, 0.0F);
    CHECK_INT(draws, 13);
    CHECK_INT(registers, 1);
    CHECK_FLOAT(leave_range, 3240000.0F);
    CHECK_FLOAT(shadow_scale, 3.0F);
    CHECK_INT(count_at, NJM_LOCATION(40, 40));
    CHECK_INT(count_shown, 0);
    CHECK_INT(count_digits, 4);
    check_point(&record->last_pos, 1.6F, 2.0F, 0.0F);
    work.pos.x = 100.5F;
    step();
    CHECK_INT(work.submode, 0);
    CHECK_INT(work.ang.y, 0);
    step(); /* past 101 of home, it turns back */
    CHECK_INT(work.submode, HIYOKO_FAR);
    CHECK_INT((Uint16)work.ang.y, 0x10000 - 0x120);
    work.pos.x = 90.0F;
    step();
    CHECK_INT(work.submode, 0);
    work.pos.x = 101.0F; /* 101 itself is near */
    work.pos.z = 0.0F;
    hiyoko_mark_far(&work, record);
    CHECK_INT(work.submode, 0);
    /* it heeds no player it hasn't seen */
    place(&players[0].pos, 101.0F, 0.0F, -500.0F);
    work.ang.y = 0;
    hiyoko_turn(&work, record);
    CHECK_INT(work.ang.y, 0);
}

TEST(how_a_hiyoko_moves)
{
    start();
    record->motion.speed.x = 1.0F;
    record->motion.speed.z = 2.0F;
    record->motion.accel.x = 0.5F;
    record->motion.accel.z = 1.0F;
    work.ang.y = 0x4000;
    hiyoko_move(&work, record);
    check_point(&work.pos, 3.0F, 0.0F, -1.5F);
    hiyoko_move(&work, record);
    CHECK_FLOAT(record->motion.speed.x, 1.6F);
    record->motion.accel.x = -5.0F;
    hiyoko_move(&work, record);
    CHECK_FLOAT(record->motion.speed.x, 0.3F);
    record->motion.accel.x = record->motion.accel.z = 0.0F;
    record->motion.speed.x = 1.0F;
    record->motion.speed.z = 2.0F;
    work.ang.y = 0;
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    hiyoko_move(&work, record);
    check_point(&work.pos, 1.0F, 0.0F, 2.0F);
}

TEST(a_step_up_sends_it_back)
{
    start();
    place(&record->last_pos, 7.0F, 8.0F, 9.0F);
    floor_y = 0.5F;
    hiyoko_keep_height(&work, record);
    check_point(&work.pos, 0.0F, 2.5F, 0.0F);
    floor_y = 0.6F;
    hiyoko_keep_height(&work, record);
    check_point(&work.pos, 7.0F, 8.0F, 9.0F);
    /* 0.3 + 2 - 2 falls short of 0.3 as a float, which is no matter */
    place(&work.pos, 1.0F, 0.0F, 3.0F);
    floor_y = 0.3F;
    hiyoko_keep_height(&work, record);
    check_point(&work.pos, 1.0F, 2.3F, 3.0F);
    place(&work.pos, 7.0F, 0.0F, 9.0F);
    floor_y = -50.0F; /* down is no matter */
    hiyoko_keep_height(&work, record);
    check_point(&work.pos, 7.0F, -48.0F, 9.0F);
}

TEST(a_hiyoko_sees_and_lays)
{
    int i;
    struct task_work *laid;

    start();
    place(&players[0].pos, 0.0F, 0.0F, -1000.0F);
    work.ang.y = 0x2000;
    step();
    CHECK_INT(work.mode, HIYOKO_LAY);
    CHECK_INT(work.submode, HIYOKO_SEES);
    CHECK_INT(work.ang.y, 0x2120);
    for (i = 0; made == 0; i++) {
        CHECK(i < 50);
        step();
        CHECK_INT(registers, 1);
        CHECK_INT(draws, 13);
    }
    CHECK_INT(i, 27);
    CHECK_INT(record->turn_speed, 0x400);
    CHECK_NEAR((Uint16)work.ang.y, 0x4000, 16);
    CHECK_INT(VARS(&work)->bombs, 1);
    CHECK_INT(TASK_TIMER(&work), 0);
    laid = &works[0];
    CHECK_PTR(tasks[0].parent, &self);
    CHECK_INT(laid->mode, BOMB_WALK); /* stepped once already */
    check_point(&laid->pos, work.pos.x + (15.0F * njCos(laid->ang.y)), 27.0F,
                work.pos.z - (15.0F * njSin(laid->ang.y)));
    CHECK_NEAR((Uint16)laid->ang.y, 0x4000, 16);
    CHECK_INT(laid->ang.x, 0);
    CHECK_INT(laid->ang.z, 0);
    CHECK_INT(count_shown, 1);
    /* a failed create counts all the same */
    TASK_TIMER(&work) = 26;
    room = 0;
    step();
    CHECK_INT(VARS(&work)->bombs, 2);
    VARS(&work)->bombs = 5;
    TASK_TIMER(&work) = 26;
    step();
    CHECK_INT(VARS(&work)->bombs, 6);
    CHECK_INT(work.mode, HIYOKO_LAY);
    TASK_TIMER(&work) = 26;
    step();
    CHECK_INT(work.mode, HIYOKO_FLEE);
    CHECK_INT(VARS(&work)->bombs, 6);
    /* it flees until they're gone */
    work.ang.y = 0;
    place(&players[0].pos, work.pos.x, 0.0F, work.pos.z - 1000.0F);
    step();
    CHECK_INT((Sint16)work.ang.y, -0x400);
    CHECK_INT(work.mode, HIYOKO_FLEE);
    CHECK_INT(registers, 2); /* it and its one bomb */
    CHECK_INT(draws, 13 * 2);
    VARS(&work)->bombs = 0;
    step();
    CHECK_INT(work.mode, HIYOKO_LAY);
    /* a bomb before its first step */
    start();
    TASK_TIMER(&work) = 26;
    hiyoko_lay_bomb(&self, &work);
    CHECK_INT(works[0].mode, BOMB_INIT);
    CHECK_INT(works[0].submode, 0);
    CHECK_INT(TASK_TIMER(&works[0]), 0);
}

TEST(a_player_hits_it)
{
    int mode, i;

    for (mode = HIYOKO_WANDER; mode <= HIYOKO_FLEE; mode++) {
        start();
        work.mode = (Sint8)mode;
        work.pos.y = 2.0F;
        TASK_TIMER(&work) = 9;
        record->motion.speed.x = 1.6F;
        place(&players[0].pos, 0.0F, 6.0F, 1500.0F);
        VARS(&work)->bombs = 1;
        hit_by(COLLISION_PLAYER);
        step();
        CHECK_INT(work.mode, HIYOKO_SPRING);
        CHECK_INT(TASK_TIMER(&work), 0);
        check_point(&record->home, work.pos.x, 2.0F, work.pos.z);
        CHECK_NEAR(record->motion.speed.z, -1.0F, 0.01F);
    }
    work.flags = 0;
    for (i = 0; work.mode == HIYOKO_SPRING; i++) {
        CHECK(i < 50);
        step();
        CHECK_INT(registers, 0);
        CHECK_INT(draws, 13);
    }
    CHECK_INT(i, 32);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    step();
    CHECK_INT(explosions, 1);
    check_point(&explosion_at, 1.0F, 7.0F, 3.0F);
    CHECK_FLOAT(explosion_scale, 1.4F);
    CHECK_INT(made, 8);
    CHECK_INT(animals, 1);
    CHECK_INT(animal_kind, 7);
    check_point(&animal_at, 1.0F, 17.0F, 3.0F);
    CHECK_INT(kills, 1);
    CHECK_PTR(self.step, task_destroy_children);
    CHECK_INT(work.mode, HIYOKO_GONE);
}

TEST(how_it_knocks_the_player)
{
    start();
    place(&work.pos, 3.0F, 4.0F, 0.0F);
    place(&players[0].pos, 0.0F, 0.0F, 0.0F);
    hiyoko_knock_back(&work, record);
    check_point(&record->motion.speed, 0.6F, 0.8F, 0.0F);
    check_point(&sped, -0.9F, 1.3F, 0.0F);
    CHECK_INT(sped_player, 0);
    place(&work.pos, 14.0F, 26.0F, 30.0F);
    place(&players[0].pos, 11.0F, 22.0F, 30.0F);
    hiyoko_knock_back(&work, record);
    check_point(&record->motion.speed, 0.6F, 0.8F, 0.0F);
}

TEST(how_it_springs)
{
    start();
    record->motion.speed.x = 0.0F;
    place(&work.pos, 10.0F, -10.0F, 20.0F);
    hiyoko_spring(&work, record);
    check_point(&record->motion.speed, -0.6F, 0.6F, -1.2F);
    check_point(&work.pos, 9.4F, -9.4F, 18.8F);
}

TEST(an_attack_explodes_it)
{
    start();
    hit_by(COLLISION_ATTACK);
    TASK_TIMER(&work) = 9;
    step();
    CHECK_INT(TASK_TIMER(&work), 0);
    CHECK_INT(work.mode, HIYOKO_EXPLODE);
    CHECK_INT(speeds, 0);
    /* gone already, it only leaves its animal */
    start();
    work.mode = HIYOKO_GONE;
    step();
    CHECK_INT(explosions, 0);
    CHECK_INT(animals, 1);
    CHECK_PTR(self.step, task_destroy_children);
}

TEST(a_hiyoko_leaves)
{
    start();
    leaving = TRUE;
    step();
    CHECK_PTR(self.step, task_destroy_children);
    CHECK_INT(kills, 0);
}

/* the chick's parts: each turned, moved and scaled about the body at 14
 * up, or the head at 4 along and 30 up */
struct part {
    Bool cylinder, head;
    Angle turn, lift;
    NJS_POINT3 at;
    NJS_VECTOR scale;
    Float color[3];
};

#define YELLOW {0.5F, 0.5F, 0.0F}
#define ORANGE {0.5F, 0.25F, 0.0F}
#define WHITE {1.0F, 1.0F, 1.0F}
#define BLACK {0.0F, 0.0F, 0.0F}

static const struct part parts[13] = {
    {0, 0, 0, 0, {0.0F, 0.0F, 0.0F}, {1.5F, 1.0F, 1.2F}, YELLOW},
    {0, 0, -0x1000, 0, {0.0F, 2.0F, 10.8F}, {1.0F, 0.6F, 0.2F}, YELLOW},
    {0, 0, 0x1000, 0, {0.0F, 2.0F, -10.8F}, {1.0F, 0.6F, 0.2F}, YELLOW},
    {0, 0, -0x1000, 0, {2.0F, -12.0F, 5.0F}, {0.8F, 0.2F, 0.5F}, ORANGE},
    {1, 0, -0x1000, 0, {0.0F, -10.0F, 4.0F}, {0.25F, 0.3F, 0.25F}, ORANGE},
    {0, 0, 0x1000, 0, {2.0F, -12.0F, -5.0F}, {0.8F, 0.2F, 0.5F}, ORANGE},
    {1, 0, 0x1000, 0, {0.0F, -10.0F, -4.0F}, {0.25F, 0.3F, 0.25F}, ORANGE},
    {0, 1, 0, 0, {0.0F, 0.0F, 0.0F}, {1.0F, 0.9F, 1.0F}, YELLOW},
    {0, 1, 0, 0, {7.0F, -2.8F, 0.0F}, {0.63F, 0.18F, 0.5F}, ORANGE},
    {0, 1, 0x1000, 0x800, {9.4F, 0.0F, 0.0F}, {0.045F, 0.225F, 0.225F}, WHITE},
    {0, 1, 0x1000, 0x800, {9.865F, 0.0F, 0.0F}, {0.003F, 0.09F, 0.09F}, BLACK},
    {0, 1, -0x1000, 0x800, {9.4F, 0.0F, 0.0F}, {0.045F, 0.225F, 0.225F}, WHITE},
    {0, 1, -0x1000, 0x800, {9.865F, 0.0F, 0.0F}, {0.003F, 0.09F, 0.09F}, BLACK},
};

/* v turned by a part's turn, then its lift */
static NJS_VECTOR turned(const struct part *part, Float x, Float y, Float z)
{
    Float along = (x * njCos(part->turn)) + (z * njSin(part->turn));
    NJS_VECTOR to;

    to.z = (z * njCos(part->turn)) - (x * njSin(part->turn));
    to.x = (along * njCos(part->lift)) - (y * njSin(part->lift));
    to.y = (along * njSin(part->lift)) + (y * njCos(part->lift));
    return to;
}

static void check_close(const NJS_VECTOR *v, NJS_VECTOR want, Float scale)
{
    CHECK_NEAR(v->x, want.x * scale, 0.0001F * scale);
    CHECK_NEAR(v->y, want.y * scale, 0.0001F * scale);
    CHECK_NEAR(v->z, want.z * scale, 0.0001F * scale);
}

/* the 13 parts as drawn at size about the origin, the eyes out by more */
static void check_chick(Float size, Float out)
{
    int i;

    CHECK_INT(draws, 13);
    CHECK_INT(_stack_size_, DEPTH);
    for (i = 0; i < 13; i++) {
        const struct part *part = &parts[i];
        NJS_VECTOR at = turned(part, part->at.x + (part->lift ? out : 0.0F),
                               part->at.y, part->at.z);

        at.x += part->head ? 4.0F : 0.0F;
        at.y += part->head ? 30.0F : 14.0F;
        check_close(&drawn[i].at, at, size);
        check_close(&drawn[i].x, turned(part, part->scale.x, 0.0F, 0.0F), size);
        check_close(&drawn[i].y, turned(part, 0.0F, part->scale.y, 0.0F), size);
        check_close(&drawn[i].z, turned(part, 0.0F, 0.0F, part->scale.z), size);
        CHECK_PTR(drawn[i].what, part->cylinder ? &marker_cylinder_object
                                                : &marker_ball_object);
        CHECK_FLOAT(drawn[i].material[0], 1.0F);
        CHECK_FLOAT(drawn[i].material[1], part->color[0]);
        CHECK_FLOAT(drawn[i].material[2], part->color[1]);
        CHECK_FLOAT(drawn[i].material[3], part->color[2]);
    }
}

static void check_placed(void)
{
    /* its body where it stands, turned a quarter */
    check_point(&drawn[0].at, 100.0F, 214.0F, 300.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -1.5F);
}

TEST(how_a_hiyoko_draws)
{
    start();
    draws = 0;
    hiyoko_draw(&work, record);
    check_chick(1.0F, 0.0F);
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    work.ang.y = 0x4000;
    draws = 0;
    hiyoko_draw(&work, record);
    check_placed();
}

TEST(a_hiyoko_in_the_editor)
{
    start();
    draws = 0;
    hiyoko_edit_draw_body(&work, 0.0F, 0.0F, 0.0F);
    check_chick(1.0F, 0.0F);
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    work.ang.y = 0x4000;
    work.scl.x = 5.0F;
    edit_mode = 1;
    step();
    check_placed();
    CHECK_INT(draws, 14);
    CHECK_INT(registers, 0);
    CHECK_PTR(drawn[13].what, &marker_cylinder_object);
    check_point(&drawn[13].at, 100.0F, 200.0F, 300.0F);
    check_point(&drawn[13].x, 15.0F, 0.0F, 0.0F);
    check_point(&drawn[13].y, 0.0F, 0.02F, 0.0F);
    check_point(&drawn[13].z, 0.0F, 0.0F, 15.0F);
    CHECK_FLOAT(drawn[13].material[0], 0.2F);
    CHECK_FLOAT(drawn[13].material[2], 1.0F);
    CHECK_INT(_stack_size_, DEPTH);
    /* its bombs stand still there */
    bomb = task_create_child(TASK_WORK, hiyoko_bomb_step, &self);
    bomb->step(bomb);
    CHECK_INT(bomb->work->mode, BOMB_INIT);
}

TEST(a_bomb_starts)
{
    start();
    random_count = 1;
    randoms[0] = UNIT / 2;
    bomb = task_create_child(TASK_WORK, hiyoko_bomb_step, &self);
    egg = bomb->work;
    place(&egg->pos, 1.0F, 2.0F, 3.0F);
    egg->timer = 5;
    egg->submode = 5;
    BOMB(egg)->steps = 5;
    players[0].mode = 9;
    bomb->step(bomb);
    CHECK_INT(players[0].mode, 9);
    CHECK_INT(egg->submode, 0);
    CHECK_INT(BOMB(egg)->steps, 0);
    fuse = LOCKON_TARGET(bomb);
    CHECK_INT(egg->mode, BOMB_WALK);
    CHECK_INT(others[0].kind, COLLISION_ENEMY);
    CHECK_INT(others[0].count, 2);
    CHECK_INT(TASK_TIMER(egg), 0);
    CHECK_INT(HOP_WAIT(egg), 45);
    CHECK_NEAR(SWAY(fuse), 0x8000, 1);
    CHECK_INT(SWAY_SPEED(fuse), 0x2c0 + 91);
    CHECK_FLOAT(fuse->motion.speed.x, 1.2F);
    CHECK_INT(fuse->turn_speed, 0x2b0);
    check_point(&fuse->home, 1.0F, 2.0F, 3.0F);
    check_point(&egg->scl, 1.0F, 1.0F, 0.0F);
}

TEST(a_bomb_hops_after_the_player)
{
    int i;

    start_bomb();
    CHECK_INT(HOP_WAIT(egg), 30);
    egg->pos.y = 0.01F;
    step_bomb();
    check_point(&egg->pos, 1.2F, 0.0F, 0.0F); /* fell to the floor */
    CHECK_INT(egg->flags, BOMB_ON_GROUND);
    CHECK_INT(draws, 13);
    CHECK_INT(registers, 1);
    CHECK_FLOAT(shadow_scale, 1.2F);
    CHECK_FLOAT(leave_range, 1690000.0F);
    for (i = 1; egg->pos.y <= 0.0F; i++) {
        CHECK(i < 60);
        step_bomb();
    }
    CHECK_INT(i, 32);
    CHECK_FLOAT(egg->pos.y, 1.0F);
    CHECK_INT(egg->flags, 0);
    CHECK_INT(TASK_TIMER(egg), 0);
    CHECK_INT(HOP_WAIT(egg), 60);
    CHECK_FLOAT(fuse->motion.speed.x, 1.2F);
    /* in the air it waits, however long */
    TASK_TIMER(egg) = 100;
    step_bomb();
    CHECK_NEAR(fuse->motion.speed.y, 0.92F, 0.0001F);
    /* it turns to the player */
    players[0].pos.x = -FAR_OFF;
    players[0].pos.z = -FAR_OFF;
    step_bomb();
    CHECK_INT(egg->ang.y, 0x2b0);
}

TEST(how_a_bomb_sways)
{
    start_bomb();
    SWAY(fuse) = 0x4000;
    SWAY_SPEED(fuse) = 0x300;
    fuse->motion.speed.x = 5.0F;
    fuse->motion.speed.z = 1.0F;
    fuse->motion.accel.x = 1.0F;
    fuse->motion.accel.z = 1.0F;
    egg->ang.y = 0x4000 - 1274;
    hiyoko_bomb_hop(egg, fuse);
    CHECK_INT(egg->ang.y, 0x4000);
    CHECK_INT(SWAY(fuse), 0x4300);
    CHECK_FLOAT(fuse->motion.speed.x, 1.2F);
    check_point(&egg->pos, 2.0F, -0.08F, -1.2F);
    fuse->motion.accel.x = -9.0F;
    hiyoko_bomb_hop(egg, fuse);
    CHECK_FLOAT(fuse->motion.speed.x, 1.2F);
    /* straight along x, and across it */
    SWAY(fuse) = 0;
    egg->ang.y = 0;
    fuse->motion.speed.z = 2.0F;
    fuse->motion.accel.z = 0.0F;
    place(&egg->pos, 0.0F, 0.0F, 0.0F);
    egg->flags = BOMB_ON_GROUND;
    TASK_TIMER(egg) = 200;
    random_count = 1;
    randoms[0] = UNIT / 2;
    hiyoko_bomb_hop(egg, fuse);
    check_point(&egg->pos, 1.2F, 1.0F, 2.0F);
    CHECK_INT(HOP_WAIT(egg), 75);
}

TEST(how_a_bomb_lands)
{
    start_bomb();
    egg->pos.y = 1.0F;
    egg->flags = BOMB_ON_GROUND;
    hiyoko_bomb_land(egg, fuse);
    CHECK_INT(egg->flags, 0);
    CHECK_FLOAT(egg->pos.y, 1.0F);
    egg->pos.y = -1.0F;
    fuse->motion.speed.y = -2.0F;
    hiyoko_bomb_land(egg, fuse);
    CHECK_INT(egg->flags, BOMB_ON_GROUND);
    CHECK_FLOAT(egg->pos.y, 0.0F);
    CHECK_FLOAT(fuse->motion.speed.y, 1.2F); /* it bounces */
    egg->pos.y = -1.0F;
    fuse->motion.speed.y = -1.3F;
    hiyoko_bomb_land(egg, fuse);
    CHECK_FLOAT(fuse->motion.speed.y, 0.0F);
    /* a speed that bounces to just 0.8 stays */
    fuse->motion.speed.y = -1.33333F;
    while (fuse->motion.speed.y * -0.6F < 0.8F) {
        fuse->motion.speed.y = nextafterf(fuse->motion.speed.y, -FAR_OFF);
    }
    CHECK(fuse->motion.speed.y * -0.6F == 0.8F);
    egg->pos.y = -1.0F;
    hiyoko_bomb_land(egg, fuse);
    CHECK_FLOAT(fuse->motion.speed.y, 0.8F);
    /* level with the floor isn't on it, and 2 under it still lands */
    egg->pos.y = 0.0F;
    hiyoko_bomb_land(egg, fuse);
    CHECK_INT(egg->flags, 0);
    place(&egg->pos, 1.0F, -2.0F, 3.0F);
    hiyoko_bomb_land(egg, fuse);
    check_point(&egg->pos, 1.0F, 0.0F, 3.0F);
    CHECK_INT(egg->flags, BOMB_ON_GROUND);
    /* a wall sends it back */
    place(&fuse->last_pos, 7.0F, 8.0F, 9.0F);
    egg->pos.y = -2.1F;
    hiyoko_bomb_land(egg, fuse);
    check_point(&egg->pos, 7.0F, 8.0F, 9.0F);
    CHECK_INT(egg->flags, 0);
}

TEST(what_lights_a_bomb)
{
    start_bomb();
    place(&players[0].pos, 33.0F, 0.0F, 0.0F);
    hiyoko_bomb_light_when_near(egg, fuse);
    CHECK_INT(egg->mode, BOMB_WALK);
    players[0].pos.x = 32.0F; /* 32 itself is far */
    player_work[2] = &players[1]; /* as is any third player */
    hiyoko_bomb_light_when_near(egg, fuse);
    CHECK_INT(egg->mode, BOMB_WALK);
    CHECK_INT(hiyoko_bomb_player_near(egg), 0);
    player_work[2] = NULL;
    players[0].pos.x = 33.0F;
    player_work[1] = &players[1];
    place(&players[1].pos, 0.0F, 0.0F, 31.0F);
    hiyoko_bomb_light_when_near(egg, fuse);
    CHECK_INT(egg->mode, BOMB_FUSE);
    CHECK_INT(BOMB(egg)->delay, 5);
    CHECK_INT(BOMB(egg)->steps, 40);
    CHECK_INT(egg->collision->shapes->push, PUSH_ALL | PUSH_FIRM(PUSH_ALL));
    CHECK_INT(hiyoko_bomb_player_near(egg), 0);
    place(&players[1].pos, 0.0F, 19.0F, 0.0F);
    CHECK_INT(hiyoko_bomb_player_near(egg), 1);
    players[1].pos.y = 20.0F;
    CHECK_INT(hiyoko_bomb_player_near(egg), 0);
    player_work[1] = NULL;
    CHECK_INT(hiyoko_bomb_player_near(egg), 0);
    player_work[0] = NULL;
    egg->mode = BOMB_WALK;
    hiyoko_bomb_light_when_near(egg, fuse);
    CHECK_INT(hiyoko_bomb_player_near(egg), 0);
    CHECK_INT(egg->mode, BOMB_WALK);
}

TEST(a_fuse_burns)
{
    static const int hidden[] = {7,  13, 18, 22, 25, 27, 29,
                                 31, 33, 35, 37, 39, 41};
    int i, next = 0;

    start_bomb();
    place(&players[0].pos, 19.0F, 0.0F, 0.0F);
    hiyoko_bomb_light_when_near(egg, fuse);
    for (i = 1; egg->mode == BOMB_FUSE; i++) {
        Bool blinks = next < 13 && i == hidden[next];

        CHECK(i < 100);
        step_bomb();
        CHECK_INT(draws, blinks ? 0 : 13);
        CHECK_INT(registers, 1);
        next += blinks;
    }
    CHECK_INT(i - 1, 41);
    CHECK_FLOAT(egg->pos.x, 0.0F); /* it waited there */
    /* else it hops on */
    start_bomb();
    place(&players[0].pos, 31.0F, 0.0F, 0.0F);
    hiyoko_bomb_light_when_near(egg, fuse);
    step_bomb();
    CHECK_FLOAT(egg->pos.x, 1.2F);
}

TEST(a_bomb_waiting_falls)
{
    start_bomb();
    place(&players[0].pos, 0.0F, 50.0F, 0.0F);
    egg->pos.y = 50.0F;
    egg->mode = BOMB_FUSE;
    BOMB(egg)->steps = 9;
    step_bomb();
    CHECK_NEAR(egg->pos.y, 49.92F, 0.0001F);
}

TEST(a_bomb_goes_off)
{
    int i;
    struct collision_shape *shapes;

    start_bomb();
    VARS(&work)->bombs = 3;
    shapes = egg->collision->shapes;
    CHECK_INT(shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
    /* only an enemy's shape sets it off */
    hit_task_by(egg, COLLISION_PLAYER);
    step_bomb();
    CHECK_INT(egg->mode, BOMB_WALK);
    hit_task_by(egg, COLLISION_ENEMY);
    TASK_TIMER(egg) = 4;
    step_bomb();
    CHECK_INT(egg->mode, BOMB_BLAST);
    CHECK_INT(egg->tick, 0);
    CHECK_INT(TASK_TIMER(egg), 0);
    CHECK_INT(shapes[0].flags & SHAPE_OFF, SHAPE_OFF);
    CHECK_INT(shapes[1].flags & SHAPE_OFF, 0);
    CHECK_FLOAT(shapes[1].radius, 2.0F);
    CHECK_INT(made, 1 + DEBRIS_COUNT);
    egg->ang.y = 0x4000;
    place(&egg->pos, 1.0F, 2.0F, 3.0F);
    for (i = 1; egg->mode == BOMB_BLAST; i++) {
        Bool red = i % 3 == 0;

        CHECK(i < 100);
        step_bomb();
        CHECK_INT(draws, 1);
        CHECK_INT(registers, 1);
        CHECK_PTR(drawn[0].what, &marker_ball_object);
        CHECK_FLOAT(drawn[0].material[0], 0.05F);
        CHECK_FLOAT(drawn[0].material[1], red ? 1.0F : 0.5F);
        CHECK_FLOAT(drawn[0].material[2], red ? 0.0F : 0.5F);
        check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
        CHECK_NEAR(drawn[0].y.y, shapes[1].radius * 0.1F, 0.0001F);
        CHECK_INT(egg->ang.y, 0x4000 + (i * 0x200));
        if (i == 1) {
            CHECK_FLOAT(shapes[1].radius, 3.6F);
            CHECK_NEAR(drawn[0].x.z, -0.36F, 0.0001F);
            CHECK_NEAR(drawn[0].z.x, 0.36F, 0.0001F);
        }
    }
    CHECK_INT(i - 1, 52);
    /* 2 and the growths' sum, which never turn back */
    CHECK_NEAR(shapes[1].radius, 2.0F + 32.8F, 0.01F);
    CHECK_FLOAT(BLAST_GROWTH(egg), 0.0F);
    CHECK_INT(_stack_size_, DEPTH);
    step_bomb();
    CHECK_INT(egg->mode, BOMB_GONE);
    CHECK_INT(kills, 0);
    step_bomb();
    CHECK_INT(kills, 1);
    CHECK_INT(VARS(&work)->bombs, 2);
}

/* @bug: a bomb that leaves range is never counted off */
TEST(a_bomb_leaves)
{
    start_bomb();
    VARS(&work)->bombs = 3;
    leaving = TRUE;
    step_bomb();
    CHECK_INT(VARS(&work)->bombs, 3);
    CHECK_INT(kills, 0);
}

TEST(how_a_bomb_draws)
{
    start_bomb();
    draws = 0;
    hiyoko_bomb_draw(egg, fuse);
    check_chick(0.2F, 0.3F);
    place(&egg->pos, 100.0F, 200.0F, 300.0F);
    egg->ang.y = 0x4000;
    draws = 0;
    hiyoko_bomb_draw(egg, fuse);
    check_point(&drawn[0].at, 100.0F, 202.8F, 300.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -0.3F);
}
