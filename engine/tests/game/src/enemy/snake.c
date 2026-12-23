/* src/enemy/snake.c: a line of segments behind a lead that circles */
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
#include "enemy/snake.c"
#undef rand

#define SOUND_RULES {SE_BURNERS, 0, 0, 0}
#include "src/enemy/enemies.h"

/* the segment at a place in the line: tasks[0] is the lead's */
#define SEG(place) (&works[place])

/* a snake past its first step, its segments past theirs */
static void start(void)
{
    world_setup();
    place(&work.pos, 10.0F, 50.0F, 30.0F);
    work.scl.z = 100.0F;
    work.ang.z = 7;
    snake_step(&self);
    task_step_children(&self);
    draws = registers = 0;
}

static void step(void)
{
    draws = registers = sounds = flame_count = 0;
    snake_step(&self);
}

TEST(a_snake_starts)
{
    int i;

    world_setup();
    random_count = 2;
    randoms[0] = UNIT / 2;
    randoms[1] = UNIT / 4;
    place(&work.pos, 10.0F, 50.0F, 30.0F);
    work.ang.x = 3;
    work.ang.y = 0x4000;
    work.ang.z = 7;
    work.scl.z = 100.0F;
    work.submode = 4;
    work.scl.x = 9.0F;
    snake_step(&self);
    CHECK_INT(work.mode, SNAKE_CIRCLE);
    CHECK_INT(BURSTS(&work), 0);
    CHECK_FLOAT(SINCE_BURN(&work), 0.0F);
    CHECK_FLOAT(WAIT(&work), 190.0F);
    CHECK_FLOAT(BOB(record), 45.0F);
    CHECK_INT(PIECE(record), 7);
    CHECK_INT(piece_found, 7);
    CHECK_PTR(self.destructor, snake_destroy);
    CHECK_INT(made, SEGMENT_COUNT);
    check_point(&record->home, 10.0F, 50.0F, 30.0F);
    for (i = 0; i < SEGMENT_COUNT; i++) {
        static const Float behind[SEGMENT_COUNT] = {0.0F,  1.0F,  6.0F,  12.0F,
                                                    23.0F, 34.0F, 45.0F, 56.0F,
                                                    67.0F, 82.5F, 90.3F};

        CHECK_INT(PLACE(SEG(i)), i);
        CHECK_PTR(tasks[i].step, snake_segment_step);
        check_point(&SEG(i)->pos, 10.0F, 50.0F + (12.0F * njSin(i * 0x2000)),
                    30.0F - behind[i]);
        CHECK_INT(SEG(i)->ang.x, 3);
        CHECK_INT(SEG(i)->ang.y, 0x4000);
        CHECK_INT(SEG(i)->ang.z, 7);
        CHECK_FLOAT(RADIUS(SEG(i)), 100.0F);
    }
    self.destructor(&self);
}

TEST(its_line_starts_behind_it)
{
    world_setup();
    place(&work.pos, 10.0F, 50.0F, 30.0F);
    work.ang.y = 0x2000;
    snake_step(&self);
    CHECK_NEAR(SEG(4)->pos.x, 10.0F - (23.0F * 0.70711F), 0.001F);
    CHECK_NEAR(SEG(4)->pos.z, 30.0F - (23.0F * 0.70711F), 0.001F);
}

TEST(the_circles_radius_is_held)
{
    static const Float asked[4] = {59.0F, 61.0F, 149.0F, 151.0F};
    static const Float given[4] = {60.0F, 61.0F, 149.0F, 150.0F};
    int i;

    for (i = 0; i < 4; i++) {
        world_setup();
        work.scl.z = asked[i];
        snake_step(&self);
        CHECK_FLOAT(RADIUS(&work), given[i]);
        CHECK_FLOAT(RADIUS(SEG(10)), given[i]);
    }
}

TEST(each_segments_shapes)
{
    static const struct {
        const struct collision_shape *shapes;
        int count;
    } want[SEGMENT_COUNT] = {
        {NULL, 0},
        {snake_head_shapes, 1},
        {snake_neck_shapes, 2},
        {snake_body_shapes, 2},
        {snake_body_shapes, 2},
        {snake_body_shapes, 2},
        {snake_body_shapes, 2},
        {snake_body_shapes, 2},
        {snake_body_shapes, 2},
        {snake_neck_shapes, 2},
        {snake_tail_shapes, 1},
    };
    int i;

    start();
    CHECK_INT(recorded, 1 + SEGMENT_COUNT);
    for (i = 0; i < SEGMENT_COUNT; i++) {
        struct collision_work *has = SEG(i)->collision;

        CHECK_INT(SEG(i)->mode, SEGMENT_MOVE);
        CHECK_PTR(tasks[i].draw, snake_segment_draw);
        CHECK_PTR(tasks[i].destructor, snake_destroy);
        CHECK(tasks[i].motion != NULL);
        if (want[i].shapes == NULL) {
            CHECK(has == NULL);
            continue;
        }
        CHECK_INT(has->kind, COLLISION_ITEM);
        CHECK_INT(has->count, want[i].count);
        CHECK_INT(memcmp(has->shapes, want[i].shapes,
                         sizeof(struct collision_shape) * want[i].count),
                  0);
    }
}

/* @bug: its parent goes to heap_free, which it never came from. the repair
 * kills the parent instead */
TEST(a_segment_without_a_record)
{
    start();
    SEG(3)->mode = SEGMENT_INIT;
    no_memory = TRUE;
    snake_segment_step(&tasks[3]);
    CHECK_PTR(freed, NULL);
    CHECK_INT(kills, 2); /* the parent's, and the segment's own */
    CHECK_INT(SEG(3)->mode, SEGMENT_INIT);
}

static Float apart(int a, int b)
{
    NJS_POINT3 *p = &SEG(a)->pos, *q = &SEG(b)->pos;

    return sqrtf(SQUARE(p->x - q->x) + SQUARE(p->y - q->y) +
                 SQUARE(p->z - q->z));
}

TEST(the_line_circles_home)
{
    int i;
    Angle turn = (Angle)(0.7F * 65536.0F / (100.0F * 2.0F * NJD_PI));

    start();
    SEG(0)->ang.y = 0x4000;
    BOB(record) = 90.0F;
    step();
    CHECK_NEAR(SEG(0)->ang.y, 0x4000 - turn, 1);
    check_point(&SEG(0)->pos, 10.0F + (100.0F * njCos(SEG(0)->ang.y)), 67.0F,
                30.0F + (100.0F * njSin(SEG(0)->ang.y)));
    CHECK_FLOAT(BOB(record), 92.0F);
    for (i = 1; i < SEGMENT_COUNT; i++) {
        CHECK_NEAR(apart(i - 1, i), snake_parts[i].spacing, 0.01F);
    }
    CHECK_INT(registers, SEGMENT_COUNT - 1);
    CHECK_INT(draws, SEGMENT_COUNT - 1);
    CHECK_INT(piece_found, 7);
    CHECK_INT(finds, 2);
    CHECK_INT(leaves, 1);
}

TEST(how_a_segment_follows)
{
    struct task_work ahead, back;

    start();
    memset(&ahead, 0, sizeof ahead);
    memset(&back, 0, sizeof back);
    PLACE(&back) = 5; /* 11 behind */
    place(&ahead.pos, 1.0F, 2.0F, 3.0F);
    /* behind along -x, on its level: it faces plainly */
    place(&back.pos, -9.0F, 2.0F, 3.0F);
    snake_follow(&ahead, &back);
    check_point(&back.pos, -10.0F, 2.0F, 3.0F);
    CHECK_NEAR(back.ang.y, 0, 1);
    CHECK_INT(back.ang.z, (Angle)(acosf(0.0F) * ANGLE_PER_RADIAN) - 0x4000);
    /* behind along z */
    place(&back.pos, 1.0F, 2.0F, 23.0F);
    snake_follow(&ahead, &back);
    check_point(&back.pos, 1.0F, 2.0F, 14.0F);
    CHECK_NEAR(back.ang.y, 0x4000, 1);
    /* below and behind: it pitches up */
    place(&back.pos, -4.0F, -3.0F, 3.0F);
    snake_follow(&ahead, &back);
    check_point(&back.pos, 1.0F - (11.0F * 0.70711F), 2.0F - (11.0F * 0.70711F),
                3.0F);
    CHECK_NEAR(back.ang.z, 0x2000, 2);
    CHECK_INT(SEGMENT(&back)->state[ROLLING], 0);
}

TEST(when_the_next_rolls)
{
    struct task_work ahead, back;

    start();
    memset(&ahead, 0, sizeof ahead);
    memset(&back, 0, sizeof back);
    PLACE(&back) = 5;
    back.pos.x = -9.0F;
    ahead.ang.x = 0x1100;
    back.ang.x = 0x100;
    snake_follow(&ahead, &back);
    CHECK_INT(SEGMENT(&back)->state[ROLLING], 0);
    ahead.ang.x = 0x1101;
    snake_follow(&ahead, &back);
    CHECK_INT(SEGMENT(&back)->state[ROLLING], 1);
}

TEST(a_segment_rolls_one_turn)
{
    int i;

    start();
    SEG(4)->ang.x = 0;
    snake_segment_roll(SEG(4));
    CHECK_INT(SEG(4)->ang.x, 0);
    SEGMENT(SEG(4))->state[ROLLING] = 1;
    for (i = 0; SEGMENT(SEG(4))->state[ROLLING]; i++) {
        CHECK(i < 1000);
        CHECK_INT(SEG(4)->ang.x, i * 0x98);
        snake_segment_roll(SEG(4));
    }
    CHECK_INT(i, 433);
    CHECK_INT(SEG(4)->ang.x, 0);
    SEGMENT(SEG(4))->state[ROLLING] = 1;
    SEG(4)->ang.x = 0x10000;
    snake_segment_roll(SEG(4));
    CHECK_INT(SEG(4)->ang.x, 0);
}

TEST(when_it_burns)
{
    int i;

    start();
    random_count = 2;
    random_next = 0;
    randoms[0] = UNIT / 2; /* no roll */
    randoms[1] = UNIT / 4; /* then the next wait */
    WAIT(&work) = 5.0F;
    SINCE_BURN(&work) = 5.0F;
    snake_burn_or_roll(&self);
    CHECK_FLOAT(SINCE_BURN(&work), 6.0F);
    CHECK_INT(random_next, 0);
    SEG(4)->tick = 9;
    snake_burn_or_roll(&self);
    CHECK_FLOAT(SINCE_BURN(&work), 1.0F);
    CHECK_FLOAT(WAIT(&work), 110.0F);
    for (i = 0; i < SEGMENT_COUNT; i++) {
        int burns = i >= HEAD_PLACE && i < TAIL_PLACE;

        CHECK_INT(SEGMENT(SEG(i))->state[BURNING], burns);
        CHECK_INT(TASK_TIMER(SEG(i)), burns ? (i - 1) * 6 : 0);
        CHECK_INT(SEG(i)->tick, 0);
        CHECK_INT(SEGMENT(SEG(i))->state[ROLLING], 0);
    }
}

TEST(when_it_rolls)
{
    int i;

    start();
    random_count = 1;
    randoms[0] = (int)(UNIT * 0.149F);
    SINCE_BURN(&work) = 1000.0F;
    snake_burn_or_roll(&self);
    CHECK_FLOAT(SINCE_BURN(&work), 1001.0F); /* it may roll or burn again */
    for (i = 0; i < SEGMENT_COUNT; i++) {
        CHECK_INT(SEGMENT(SEG(i))->state[ROLLING], i == 0);
        CHECK_INT(SEGMENT(SEG(i))->state[BURNING], 0);
    }
    randoms[0] = (int)(UNIT * 0.151F);
    SEGMENT(SEG(0))->state[ROLLING] = 0;
    snake_burn_or_roll(&self);
    CHECK_INT(SEGMENT(SEG(0))->state[ROLLING], 0);
    CHECK_INT(SEGMENT(SEG(1))->state[BURNING], 1);
}

TEST(a_segments_burners)
{
    int i, fired = 0;
    struct task_work *burning = SEG(SOUND_PLACE);

    start();
    place(&burning->pos, 100.0F, 200.0F, 300.0F);
    burning->ang.x = burning->ang.z = 0;
    burning->ang.y = 0x4000; /* x to -z, z to x */
    burning->tick = 0;
    burning->timer = 3;
    SEGMENT(burning)->state[BURNING] = 1;
    for (i = 0; SEGMENT(burning)->state[BURNING]; i++) {
        CHECK(i < 100);
        flame_count = sounds = 0;
        snake_segment_burn(burning);
        CHECK_INT(flame_count, i < 4 ? 0 : 2);
        CHECK_INT(sounds, i < 4 ? 0 : 1);
        fired += flame_count;
    }
    CHECK_INT(fired, 2 * 18);
    CHECK_INT(SEGMENT(burning)->state[BURN_STEPS], 0);
    CHECK_INT(sound_last, SE_BURNERS);
    check_point(&sound_at, 100.0F, 200.0F, 300.0F);
    check_point(&flames[0].pos, 112.0F, 195.0F, 296.0F);
    check_point(&flames[0].speed, 1.15F, 0.0F, -0.35F);
    check_point(&flames[1].pos, 88.0F, 195.0F, 296.0F);
    check_point(&flames[1].speed, -1.15F, 0.0F, -0.35F);
    CHECK_FLOAT(flames[0].scale, 1.0F);
    CHECK_FLOAT(flames[1].scale, 1.0F);
    CHECK_INT(_stack_size_, DEPTH);
    /* another place burns without a sound */
    SEGMENT(SEG(4))->state[BURNING] = 1;
    SEG(4)->tick = 5;
    SEG(4)->ang.y = 0;
    SEG(4)->ang.z = 0x4000; /* x to y, y to -x */
    place(&SEG(4)->pos, 0.0F, 0.0F, 0.0F);
    sounds = flame_count = 0;
    snake_segment_burn(SEG(4));
    CHECK_INT(sounds, 0);
    check_point(&flames[0].pos, 5.0F, 4.0F, 12.0F);
    SEG(4)->ang.z = 0;
    SEG(4)->ang.x = 0x4000; /* y to z, z to -y */
    snake_segment_burn(SEG(4));
    check_point(&flames[2].pos, 4.0F, -12.0F, -5.0F);
}

TEST(how_a_segment_draws)
{
    int i;

    start();
    for (i = 0; i < SEGMENT_COUNT; i++) {
        place(&SEG(i)->pos, 100.0F, 200.0F, 300.0F);
        SEG(i)->ang.x = SEG(i)->ang.z = 0;
        SEG(i)->ang.y = 0x4000;
        draws = 0;
        texture_now = NULL;
        tasks[i].draw(&tasks[i]);
        CHECK_INT(draws, i > 0);
        CHECK_PTR(texture_now, snake_parts[i].texlist);
        CHECK_FLOAT(view_radius, 20.0F);
        if (i > 0) {
            CHECK_PTR(drawn[0].what, snake_parts[i].object);
            check_point(&drawn[0].at, 100.0F, 200.0F, 292.0F);
            check_point(&drawn[0].x, 0.0F, 0.0F, 1.0F);
            CHECK_NEAR(drawn[0].x.x, 0.0F, 0.00002F);
        }
    }
    draws = 0;
    SEG(3)->ang.y = 0;
    SEG(3)->ang.z = 0x4000;
    snake_segment_draw_part(SEG(3));
    check_point(&drawn[0].at, 100.0F, 208.0F, 300.0F);
    SEG(3)->ang.z = 0;
    SEG(3)->ang.x = 0x4000;
    snake_segment_draw_part(SEG(3));
    check_point(&drawn[1].at, 108.0F, 200.0F, 300.0F);
    check_point(&drawn[1].y, 0.0F, 0.0F, 1.0F);
    in_view = FALSE;
    snake_segment_draw_part(SEG(3));
    CHECK_INT(draws, 2);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(a_hit_breaks_it_up)
{
    int i;

    start();
    step();
    record->lockon = NULL;
    LOCKON_TARGET(&tasks[2])->lockon = (void *)&self;
    hit_task_by(SEG(4), COLLISION_PLAYER);
    players[0].flags = PLAYER_BALL;
    step();
    CHECK_INT(SEG(4)->mode, SEGMENT_WAIT);
    CHECK_INT(work.flags & SNAKE_HIT, SNAKE_HIT);
    CHECK_INT(VARS(&work)->hit_place, 4);
    CHECK(record->flags & LOCKON_HIT);
    CHECK_INT(work.mode, SNAKE_CIRCLE);
#ifdef SA_US
    CHECK_INT(stops, 1);
#endif
    CHECK_INT(speeds, 1); /* the ball bounces off */
    CHECK_INT(sped_player, 0);
    step();
    CHECK_INT(work.mode, SNAKE_BREAK_UP);
#ifdef SA_US
    CHECK_INT(stops, 2);
#else
    CHECK_INT(stops, 0);
#endif
    for (i = 0; i < SEGMENT_COUNT; i++) {
        int away = i < 4 ? 4 - i : i - 4;

        CHECK_INT(TASK_TIMER(SEG(i)), away * 3);
        /* only what is locked on takes the hit's mark */
        CHECK_INT((LOCKON_TARGET(&tasks[i])->flags & LOCKON_HIT) != 0, i == 2);
        CHECK_INT(SEG(i)->mode, i == 4 ? SEGMENT_GONE : SEGMENT_WAIT);
    }
    CHECK_INT(BURSTS(&work), 1);
    CHECK_INT(explosions, 1);
    for (i = 0; work.mode == SNAKE_BREAK_UP; i++) {
        CHECK(i < 100);
        CHECK_INT(registers, 0);
        step();
    }
    CHECK_INT(i, 19); /* 18 steps to the tail's, and one to see it */
    CHECK_INT(explosions, SEGMENT_COUNT);
    CHECK_INT(animals, 1);
    CHECK_INT(kills, 0);
    step();
    CHECK_INT(piece_taken, 7);
    CHECK_INT(child_destroys, 1);
    CHECK_INT(kills, 1);
}

TEST(what_hits_a_segment)
{
    start();
    snake_segment_take_hit(&tasks[4]);
    CHECK_INT(SEG(4)->mode, SEGMENT_MOVE);
    /* an attack counts as a player's, and other kinds only break it */
    hit_task_by(SEG(4), COLLISION_ATTACK);
    snake_segment_take_hit(&tasks[4]);
    CHECK(record->flags & LOCKON_HIT);
    CHECK_INT(work.flags, SNAKE_HIT);
    start();
    hit_task_by(SEG(4), COLLISION_OBJECT);
    players[0].flags = PLAYER_BALL;
    snake_segment_take_hit(&tasks[4]);
    CHECK(!(record->flags & LOCKON_HIT));
    CHECK_INT(SEG(4)->mode, SEGMENT_WAIT);
    CHECK_INT(work.flags, SNAKE_HIT);
    CHECK_INT(stops, 0);
    CHECK_INT(speeds, 0);
    /* the second player bounces itself */
    start();
    player_work[1] = &players[1];
    players[1].flags = PLAYER_BALL;
    hit_task_by(SEG(4), COLLISION_PLAYER);
    player_task.work = &players[1];
    snake_segment_take_hit(&tasks[4]);
    CHECK_INT(speeds, 1);
    CHECK_INT(sped_player, 1);
}

TEST(without_a_players_hit_nothing_is_marked)
{
    start();
    LOCKON_TARGET(&tasks[2])->lockon = (void *)&self;
    work.flags = SNAKE_HIT;
    VARS(&work)->hit_place = 0;
    snake_take_hit(&self);
    CHECK(!(LOCKON_TARGET(&tasks[2])->flags & LOCKON_HIT));
    CHECK_INT(TASK_TIMER(SEG(10)), 30);
}

TEST(how_a_segment_bursts)
{
    start();
    place(&SEG(4)->pos, 1.0F, 2.0F, 3.0F);
    snake_segment_burst(&tasks[4]);
    CHECK_FLOAT(explosion_scale, 1.2F);
    check_point(&explosion_at, 1.0F, 2.0F, 3.0F);
    CHECK_INT(animals, 0);
    CHECK_INT(BURSTS(&work), 1);
    CHECK_INT(SEG(4)->mode, SEGMENT_GONE);
    place(&SEG(5)->pos, 4.0F, 5.0F, 6.0F);
    snake_segment_burst(&tasks[5]);
    CHECK_FLOAT(explosion_scale, 0.4F);
    CHECK_INT(animals, 1);
    CHECK_INT(animal_kind, 3);
    check_point(&animal_at, 4.0F, 5.0F, 6.0F);
    CHECK_INT(BURSTS(&work), 2);
}

TEST(a_segment_waits_its_turn)
{
    start();
    SEG(4)->mode = SEGMENT_WAIT;
    SEG(4)->tick = 0;
    SEG(4)->timer = 2;
    draws = 0;
    snake_segment_step(&tasks[4]);
    CHECK_INT(draws, 2);
    snake_segment_step(&tasks[4]);
    CHECK_INT(draws, 4);
    CHECK_INT(explosions, 0);
    snake_segment_step(&tasks[4]);
    CHECK_INT(draws, 5);
    CHECK_INT(explosions, 1);
    /* gone, it does nothing. nothing puts it at its end */
    snake_segment_step(&tasks[4]);
    CHECK_INT(draws, 5);
    CHECK_INT(destroys, 0);
    SEG(4)->mode = SEGMENT_END;
    snake_segment_step(&tasks[4]);
    CHECK_INT(destroys, 1);
    CHECK_PTR(destroyed, &tasks[4]);
}

TEST(a_snake_leaves)
{
    start();
    leaving = TRUE;
    step();
    CHECK_INT(child_destroys, 1);
    CHECK_INT(draws, 0);
    CHECK_INT(finds, 2);
    CHECK_INT(kills, 0);
}

TEST(a_snake_in_the_editor)
{
    static const Float radii[3] = {1.0F, 100.0F, 1000.0F};
    int i;

    for (i = 0; i < 3; i++) {
        world_setup();
        edit_mode = 1;
        place(&work.pos, 1.0F, 2.0F, 3.0F);
        work.ang.y = 0x4000;
        work.scl.z = radii[i];
        step();
        CHECK_INT(made, 0);
        CHECK_INT(draws, 1);
        CHECK_PTR(drawn[0].what, &snake_head_object);
        CHECK_PTR(drawn[0].texlist, &e_snake_texlist);
        check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
        check_point(&drawn[0].x, 1.0F, 0.0F, 0.0F);
        CHECK_NEAR(drawn[0].x.z, 0.0F, 0.00002F);
        CHECK_INT(_stack_size_, DEPTH);
        CHECK_FLOAT(work.scl.z, radii[i]);
    }
}
