/* src/enemy/saru.c: the monkey, what it throws, and the blast */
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
#include "enemy/saru.c"
#undef rand

#define SOUND_RULES {SE_CHEER, 0, 0, 0}, {SE_LAND, 0, 0, 0}, {SE_THROW, 0, 0, 0}
#define TASK_RULES {saru_blast_step, 5}
#include "src/enemy/enemies.h"

static int untimed, untimed_begins, reads;

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
    untimed_begins += begin ? 1 : 0;
    CHECK(untimed >= 0);
}

void present_read(struct task *task, void *block, Uint32 bytes)
{
    CHECK_PTR(task, &self);
    CHECK_PTR(block, &record->frame);
    CHECK_PTR((char *)block + bytes, &record->next_action + 1);
    reads++;
}

/* the hand's node in the pose, which stands on the matrix it finds */
static NJS_POINT3 hand_at;
static Float posed;

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK(base == NULL);
    CHECK_INT(node, SARU_HAND);
    CHECK_PTR(action, record->action);
    posed = frame;
    njPushMatrix(NULL);
    njTranslateV(NULL, &hand_at);
    njGetMatrix(out);
    njPopMatrix(1);
    return TRUE;
}

static struct {
    NJS_POINT3 pos;
    NJS_VECTOR speed;
} sparks[8];
static int spark_count;

void spark_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float unused)
{
    sparks[spark_count % 8].pos = *pos;
    sparks[spark_count++ % 8].speed = *speed;
}

static int domes_ready, dome_scroll;
static Float dome_blend, dome_alpha;

void blast_dome_init(void)
{
    domes_ready++;
}

void blast_dome_scroll(int scroll)
{
    dome_scroll = scroll;
}

void blast_dome_blend(Float blend)
{
    dome_blend = blend;
}

void blast_dome_set_alpha(Float alpha)
{
    dome_alpha = alpha;
}

void blast_dome_draw(void)
{
    draw_note(&blast_dome_texlist, 0.0F);
}

static int carried;

Bool carry_set_kind(struct task_work *of, struct task_motion *motion,
                    enum carry_kind kind)
{
    carried = kind;
    return TRUE;
}

static NJS_MOTION motions_of[6];
static NJS_OBJECT objects_of[6];

static void action_setup(NJS_ACTION *action, int at, int frames)
{
    motions_of[at].nbFrame = frames;
    action->motion = &motions_of[at];
    action->object = &objects_of[at];
}

static void data_setup(void)
{
    action_setup(&saru_hop_action, 0, 10);
    action_setup(&saru_walk_action, 1, 12);
    action_setup(&saru_throw_action, 2, 14);
    action_setup(&saru_fidget_action, 3, 8);
    action_setup(&saru_jump_action, 4, 9);
    action_setup(&saru_flip_action, 5, 11);
    memset(&hand_at, 0, sizeof hand_at);
    untimed = untimed_begins = reads = spark_count = domes_ready = 0;
    carried = -1;
}

/* a saru 20 out along x from its home at the origin, of weakness 100 and
 * with piece 5 */
static void start(void)
{
    world_setup();
    data_setup();
    place(&work.scl, 0.0F, 0.0F, 20.0F);
    work.ang.z = 0x6405;
    saru_start(&self);
    draws = 0;
}

/* a saru in one mode, playing the hop with no blend */
static void enter(int mode)
{
    start();
    work.mode = (Sint8)mode;
    record->frame = 0.0F;
}

static void step(void)
{
    draws = registers = puff_count = 0;
    self.step(&self);
}

static void rolls(int first, int second, int third)
{
    random_next = 0;
    random_count = 3;
    randoms[0] = first;
    randoms[1] = second;
    randoms[2] = third;
}

TEST(a_saru_starts)
{
    world_setup();
    data_setup();
    random_count = 1;
    randoms[0] = UNIT / 2;
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    place(&work.scl, 0.0F, 0.0F, 20.0F);
    work.ang.x = 0x4000;
    work.ang.y = 0x1234;
    work.ang.z = 0x56405;
    work.timer = 9;
    work.flags = SARU_TO_GROUND | SARU_HOLDING | SARU_HIT_PLAYER | SARU_HIT_NEW;
    saru_start(&self);
    CHECK_INT(collision.kind, COLLISION_ENEMY);
    CHECK_INT(collision.count, 1);
    CHECK_INT(work.tick, 10);
    CHECK_INT(TASK_TIMER(&work), 0);
    CHECK_INT(work.flags, SARU_SOLID);
    CHECK_INT(work.submode, SARU_BOMB);
    CHECK_INT(WEAKNESS(&work), 0x64);
    CHECK_INT((int)PIECE(record), 5);
    CHECK_INT(piece_found, 5);
    check_point(&record->home, 1.0F, 2.0F, 3.0F);
    check_point(&work.pos, 1.0F, 2.0F, -17.0F);
    check_point(&work.scl, 1.0F, 1.0F, 20.0F);
    CHECK_INT(record->turn_speed, 0xe0);
    CHECK_INT(record->aim_y, 0x1234);
    CHECK_FLOAT(record->frame, 3.0F);
    CHECK_FLOAT(record->next_frame, 0.0F);
    CHECK_PTR(record->action, &saru_hop_action);
    CHECK_PTR(record->next_action, &saru_hop_action);
    CHECK_FLOAT(record->shadow_size, 1.6F);
    CHECK_FLOAT(record->shadow_ratio, 1.0F);
    CHECK_FLOAT(HELD_SCALE(record), 0.0F);
    CHECK((record->flags & (ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW)) ==
          (ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW));
    CHECK_INT(record->flags & (ENEMY_BLENDING | ENEMY_ON_GROUND), 0);
    CHECK_PTR(self.step, saru_step);
    CHECK_PTR(self.draw, saru_draw);
    CHECK_PTR(self.destructor, saru_destroy);
    self.destructor(&self);
}

TEST(what_a_sarus_scales_ask)
{
    static const Float throws[4] = {-0.1F, 0.0F, 999.0F, 1000.0F};
    static const int arms[4] = {SARU_TOGEBALL, SARU_BOMB, SARU_BOMB,
                                SARU_UNARMED};
    int i;

    for (i = 0; i < 4; i++) {
        world_setup();
        data_setup();
        place(&work.scl, i == 0 ? -0.1F : 0.0F, throws[i],
              i == 0 ? 0.5F : 2.0F);
        saru_start(&self);
        CHECK_INT(work.submode, arms[i]);
        CHECK_INT(work.flags & SARU_TO_GROUND, i == 0 ? SARU_TO_GROUND : 0);
        CHECK_FLOAT(work.scl.z, i == 0 ? 1.0F : 2.0F);
    }
}

TEST(a_ring_of_dust)
{
    int i;

    start();
    place(&work.pos, 10.0F, 20.0F, 30.0F);
    puff_count = 0;
    saru_dust_ring(&work, record);
    CHECK_INT(puff_count, 8);
    for (i = 0; i < 8; i++) {
        CHECK_PTR(puff_kinds[i], &saru_dust);
        check_point(&puffs[i].pos, 10.0F + njCos(i * 0x2000), 18.0F,
                    30.0F - njSin(i * 0x2000));
        check_point(&puffs[i].speed, 0.5F * njCos(i * 0x2000), 0.0F,
                    -0.5F * njSin(i * 0x2000));
        CHECK_NEAR(puffs[i].speed.x, 0.5F * njCos(i * 0x2000), 2.0e-5F);
        CHECK_NEAR(puffs[i].speed.z, -0.5F * njSin(i * 0x2000), 2.0e-5F);
    }
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(a_saru_keeps_to_the_ground)
{
    start();
    floor_y = 7.0F;
    work.pos.y = 50.0F;
    saru_to_ground(&work, record);
    CHECK_FLOAT(work.pos.y, 50.0F);
    work.flags |= SARU_TO_GROUND;
    saru_to_ground(&work, record);
    CHECK_FLOAT(work.pos.y, 11.0F);
    CHECK_FLOAT(shadow_scale, 1.0F);
}

/* the saru at (1, 2, 3), its scale about to spring, a quarter turn in all */
static void pose(void)
{
    start();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    place(&work.scl, 0.8F, 1.2F, 20.0F);
    work.ang.x = 0x3000;
    work.ang.y = 0x1000;
    record->frame = 4.0F;
    material[0] = 9.0F;
    draws = reads = 0;
}

static void check_saru(const void *what, Float frame, Float y)
{
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, what);
    CHECK_NEAR(drawn[0].frame, frame, 0.0001F);
    CHECK_PTR(drawn[0].texlist, &e_saru_texlist);
    CHECK_FLOAT(drawn[0].material[0], 0.0F);
    check_point(&drawn[0].at, 1.0F, y, 3.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, 0.96F);
    CHECK_NEAR(drawn[0].x.x, 0.0F, 2.0e-5F);
    check_point(&drawn[0].y, 0.0F, 1.44F, 0.0F);
    check_point(&drawn[0].z, -0.96F, 0.0F, 0.0F);
    CHECK_INT(_stack_size_, DEPTH);
}

static void draw_kind(int kind)
{
    draws = 0;
    if (kind == 0) {
        self.draw(&self);
    } else if (kind == 1) {
        saru_draw_standing(&work, record);
    } else if (kind == 2) {
        saru_draw_walking(&work, record);
    } else {
        saru_draw_throwing(&self, record);
    }
}

TEST(how_a_saru_draws)
{
    int kind;

    for (kind = 0; kind < 4; kind++) {
        Float y = kind == 2 ? 3.0F : 2.0F;

        pose();
        LIFT(record) = 2.5F;
        draw_kind(kind);
        check_saru(&saru_hop_action, 4.0F, y);
        CHECK_NEAR(work.scl.y, kind == 0 ? 1.2F : 1.136F, 0.0001F);
        CHECK_INT(reads, kind == 0 ? 1 : 0);
        /* blending */
        pose();
        LIFT(record) = 2.5F;
        BLEND_TO(record, &saru_throw_action, 0.3F, 6.0F);
        record->blend = 0.5F;
        draw_kind(kind);
        check_saru(&objects_of[0], 0.5F, y);
        CHECK_NEAR(link_ratio, 0.5F, 0.0001F);
        CHECK_PTR(linked.motion[0], &motions_of[0]);
        CHECK_PTR(linked.motion[1], &motions_of[2]);
        CHECK_FLOAT(linked.frame[0], 4.0F);
        CHECK_FLOAT(linked.frame[1], 6.0F);
        CHECK_NEAR(record->blend, kind == 0 ? 0.5F : 0.8F, 0.0001F);
        CHECK_PTR(record->action, &saru_hop_action);
        if (kind == 0) {
            continue;
        }
        draw_kind(kind);
        CHECK_FLOAT(record->blend, 0.0F);
        CHECK_FLOAT(record->frame, 6.0F);
        CHECK_PTR(record->action, &saru_throw_action);
        CHECK_INT(record->flags & ENEMY_BLENDING, 0);
    }
}

TEST(which_draws_a_view_stops)
{
    int kind;

    for (kind = 0; kind < 4; kind++) {
        pose();
        floor_y = 50.0F;
        work.flags |= SARU_TO_GROUND;
        in_view = FALSE;
        draw_kind(kind);
        CHECK_INT(draws, kind < 2 ? 0 : 1);
        CHECK_FLOAT(work.scl.y == 1.2F, kind < 2);
        CHECK_FLOAT(work.pos.y, kind == 2 ? 54.0F : 2.0F);
        in_view = TRUE;
        draw_kind(kind);
        if (kind < 2) {
            CHECK_FLOAT(view_radius, 20.0F);
        }
        CHECK_FLOAT(work.pos.y, kind == 1 || kind == 2 ? 54.0F : 2.0F);
    }
    pose();
    self.motion = NULL;
    self.draw(&self);
    self.motion = (struct task_motion *)record;
    CHECK_INT(draws, 0);
}

/* the split frame's second picture lifts a walk, and holds back a blend
 * that the first step of a frame advances */
TEST(the_second_picture_of_a_saru)
{
    static const int modes[5] = {SARU_WAIT, SARU_WALK_ON, SARU_WALK_BACK,
                                 SARU_THROW, SARU_CHEER};
    int i;

    for (i = 0; i < 5; i++) {
        Bool walks = i == 1 || i == 2;

        pose();
        work.mode = (Sint8)modes[i];
        LIFT(record) = 2.5F;
        BLEND_TO(record, &saru_throw_action, 0.2F, 6.0F);
        record->blend = 0.5F;
        self.draw(&self);
        CHECK_NEAR(link_ratio, 0.5F, 0.0001F);
        CHECK_NEAR(drawn[0].at.y, 2.0F, 0.0001F);
        frame_redrawing = TRUE;
        self.draw(&self);
        frame_redrawing = FALSE;
        CHECK_NEAR(link_ratio, i == 0 || i == 4 ? 0.4F : 0.5F, 0.0001F);
        CHECK_NEAR(drawn[1].at.y, walks ? 3.0F : 2.0F, 0.0001F);
    }
}

TEST(what_a_saru_holds)
{
    int arms;

    for (arms = SARU_BOMB; arms <= SARU_TOGEBALL; arms++) {
        pose();
        place(&work.scl, 1.0F, 1.0F, 20.0F);
        place(&hand_at, 1.0F, 2.0F, 3.0F);
        record->action = &saru_throw_action;
        record->frame = 9.5F;
        work.submode = (Sint8)arms;
        work.flags |= SARU_HOLDING;
        HELD_SCALE(record) = 0.4F;
        draw_kind(3);
        CHECK_FLOAT(posed, 9.5F);
        CHECK_INT(draws, 2);
        CHECK_PTR(drawn[0].what, &saru_throw_action);
        CHECK_PTR(drawn[1].what,
                  arms == SARU_BOMB ? &saru_bomb : &togeball_object);
        CHECK_PTR(drawn[1].texlist, arms == SARU_BOMB
                                        ? &e_bomb_texlist
                                        : &togeball_togeball_texlist);
        /* at the hand, half a turn from the saru, and half grown */
        check_point(&drawn[1].at, 1.0F - 3.6F, 2.0F + 2.4F + 0.5F, 3.0F + 1.2F);
        check_point(&drawn[1].x, 0.0F, 0.0F, 0.5F);
        CHECK_NEAR(drawn[1].x.x, 0.0F, 1.0e-5F);
        check_point(&drawn[1].y, 0.0F, 0.5F, 0.0F);
        CHECK_NEAR(HELD_SCALE(record), 0.5F, 0.0001F);
        CHECK_INT(made, 0);
        CHECK_INT(_stack_size_, DEPTH);
        /* it lets go past 9.5 */
        HELD_SCALE(record) = 0.95F;
        record->frame = 9.6F;
        work.ang.z = 77;
        draw_kind(3);
        check_point(&drawn[1].y, 0.0F, 1.0F, 0.0F);
        CHECK_INT(work.flags & SARU_HOLDING, 0);
        CHECK_FLOAT(HELD_SCALE(record), 0.0F);
        CHECK_INT(made, 1);
        CHECK_PTR(tasks[0].step, saru_bomb_start);
        CHECK_PTR(tasks[0].parent, &self);
        CHECK_INT(works[0].submode, arms);
        check_point(&works[0].pos, 1.0F, 2.0F, 3.0F);
        CHECK_INT(works[0].ang.x, 0x3000);
        CHECK_INT(works[0].ang.y, 0x1000);
        CHECK_INT(works[0].ang.z, 77);
        draw_kind(3);
        CHECK_INT(draws, 1);
        CHECK_INT(made, 1);
        CHECK_INT(_stack_size_, DEPTH);
    }
    /* with no task for a bomb, it's gone all the same */
    work.flags |= SARU_HOLDING;
    room = 0;
    draw_kind(3);
    CHECK_INT(work.flags & SARU_HOLDING, 0);
}

/* the heading for a player at (x, 0, z) from home */
static Angle heading_for(Float x, Float z)
{
    place(&players[0].pos, 1.0F + x, 2.0F, 3.0F + z);
    saru_choose_heading(&work, record);
    return (Uint16)record->heading;
}

TEST(where_a_saru_heads)
{
    start();
    place(&record->home, 1.0F, 2.0F, 3.0F);
    rolls(UNIT / 8, UNIT / 8, UNIT / 8);
    CHECK_NEAR(heading_for(160.1F, 0.0F), 0x2000, 1);
    CHECK_NEAR((Sint16)heading_for(159.9F, 0.0F), 0, 1);
    CHECK_NEAR(heading_for(0.0F, -100.0F), 0x4000, 1);
    CHECK_NEAR(heading_for(0.0F, -40.1F), 0x4000, 1);
    /* away from one close by */
    CHECK_NEAR(heading_for(0.0F, -39.9F), 0xc000, 1);
    CHECK_NEAR(heading_for(39.9F, 0.0F), 0x8000, 1);
    /* its height counts */
    place(&players[0].pos, 1.0F, 200.0F, 3.0F);
    saru_choose_heading(&work, record);
    CHECK_NEAR(record->heading, 0x2000, 1);
}

static void check_mode(int to, NJS_ACTION *action, Float speed, Float frame)
{
    CHECK_INT(work.mode, to);
    CHECK_INT(TASK_TIMER(&work), 0);
    CHECK_INT(record->flags & ENEMY_BLENDING, ENEMY_BLENDING);
    CHECK_PTR(record->next_action, action);
    CHECK_NEAR(record->blend_speed, speed, 0.0001F);
    CHECK_FLOAT(record->next_frame, frame);
}

TEST(how_a_saru_reacts)
{
    enter(SARU_HOP);
    TASK_TIMER(&work) = 101;
    record->next_frame = 7.0F;
    place(&players[0].pos, 220.0F, 0.0F, 0.0F); /* 200 off */
    CHECK_INT(saru_react(&work, record), FALSE);
    CHECK_INT(work.mode, SARU_HOP);
    players[0].pos.x = 219.9F;
    TASK_TIMER(&work) = 100;
    CHECK_INT(saru_react(&work, record), FALSE);
    CHECK_INT(work.mode, SARU_HOP);
    TASK_TIMER(&work) = 101;
    CHECK_INT(saru_react(&work, record), FALSE);
    CHECK_INT(record->last_mode, SARU_HOP);
    check_mode(SARU_FACE, &saru_hop_action, 0.1F, 0.0F);
    /* 25 off, and closer */
    enter(SARU_HOP);
    players[0].pos.x = 45.0F;
    CHECK_INT(saru_react(&work, record), FALSE);
    CHECK_INT(work.mode, SARU_HOP);
    players[0].pos.x = 44.9F;
    TASK_TIMER(&work) = 9;
    record->next_frame = 7.0F;
    record->next_action = NULL;
    rolls(UNIT / 2, 0, 0);
    record->heading = 7;
    CHECK_INT(saru_react(&work, record), TRUE);
    CHECK_INT(record->last_mode, SARU_HOP);
    check_mode(SARU_TURN_BACK, &saru_hop_action, 0.5F, 0.0F);
    CHECK(record->heading != 7);
    rolls(UNIT / 2 + 1, 0, 0);
    CHECK_INT(saru_react(&work, record), TRUE);
    check_mode(SARU_TURN_ON, &saru_hop_action, 0.5F, 0.0F);
    /* a new hit, from any range */
    enter(SARU_HOP);
    work.flags |= SARU_HIT_NEW;
    CHECK_INT(saru_react(&work, record), FALSE);
    work.flags |= SARU_HIT_PLAYER;
    work.flags &= ~SARU_HIT_NEW;
    CHECK_INT(saru_react(&work, record), FALSE);
    work.flags |= SARU_HIT_NEW;
    TASK_TIMER(&work) = 9;
    record->next_frame = 7.0F;
    record->next_action = NULL;
    CHECK_INT(saru_react(&work, record), TRUE);
    check_mode(SARU_FACE, &saru_hop_action, 0.1F, 0.0F);
    CHECK_INT(work.flags & (SARU_HIT_NEW | SARU_HIT_PLAYER), SARU_HIT_PLAYER);
}

TEST(a_saru_waits)
{
    enter(SARU_WAIT);
    rolls(0, 0, 0);
    work.tick = 9;
    SWAY(record) = 0x4000;
    TASK_TIMER(&work) = 9;
    step();
    CHECK_INT(work.mode, SARU_WAIT);
    CHECK_FLOAT(record->frame, 3.5F);
    CHECK_INT(SWAY(record), 0x4600);
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 1);
    CHECK_INT(TASK_TIMER(&work), 10);
    CHECK_INT(reads, 1);
    CHECK_INT(piece_found, 5);
    CHECK_FLOAT(leave_range, 490000.0F);
    CHECK_FLOAT(record->last_pos.x, 20.0F);
    /* no sway in a blend */
    record->flags |= ENEMY_BLENDING;
    record->blend_speed = 0.0F;
    work.tick = 99;
    step();
    CHECK_INT(SWAY(record), 0x4600);
    work.flags &= ~SARU_SOLID;
    step();
    CHECK_INT(registers, 0);
    leaving = TRUE;
    step();
    CHECK_INT(draws, 0);
    /* a player close by stirs it first */
    leaving = FALSE;
    place(&players[0].pos, 21.0F, 0.0F, 0.0F);
    TASK_TIMER(&work) = 200;
    step();
    CHECK_INT(work.mode, SARU_TURN_BACK);
}

/* what a saru does next, by its rolls */
static void after_wait(int first, int second, int third)
{
    Uint16 hit = work.flags & SARU_HIT_PLAYER;

    enter(SARU_WAIT);
    work.flags |= hit;
    work.tick = 9;
    TASK_TIMER(&work) = 10;
    SWAY(record) = 0x100;
    rolls(first, second, third);
    record->next_frame = 7.0F;
    record->next_action = NULL;
    saru_wait(&work, record);
    CHECK_INT(SWAY(record), 0);
    CHECK_INT(record->last_mode, SARU_WAIT);
}

TEST(what_a_saru_does_next)
{
    start();
    /* its weakness, 100, times 0.003 */
    after_wait(UNIT * 29 / 100, UNIT / 2 + 1, 0);
    check_mode(SARU_HOP, &saru_hop_action, 0.3F, 0.0F);
    after_wait(UNIT * 29 / 100, UNIT / 2, 0);
    check_mode(SARU_FIDGET, &saru_fidget_action, 0.085F, 0.0F);
    after_wait(UNIT * 31 / 100, UNIT / 8, 0);
    CHECK_INT(work.mode, SARU_TURN_BACK);
    CHECK_INT(TASK_TIMER(&work), 0);
    CHECK_NEAR(record->heading, 0x2000, 1);
    after_wait(UNIT * 64 / 100, UNIT / 8, 0);
    CHECK_INT(work.mode, SARU_TURN_BACK);
    after_wait(UNIT * 66 / 100, UNIT / 8, 0);
    CHECK_INT(work.mode, SARU_TURN_ON);
    CHECK_INT(TASK_TIMER(&work), 0);
    CHECK_NEAR(record->heading, 0x2000, 1);
    /* it cheers for a hit */
    work.flags |= SARU_HIT_PLAYER;
    after_wait(UNIT * 29 / 100, UNIT / 2 + 1, 0);
    check_mode(SARU_CHEER, &saru_jump_action, 0.085F, 0.0F);
    CHECK_INT(sound_last, SE_CHEER);
    after_wait(UNIT * 29 / 100, UNIT / 2, 0);
    check_mode(SARU_CHEER, &saru_flip_action, 0.085F, 0.0F);
    CHECK_INT(sounds, 1);
}

/* a stretch of an action: how fast it plays, and what follows */
static void check_play(int mode, Float rate, int rolled, int to, int ticks,
                       NJS_ACTION *action, Float speed, Float frame)
{
    int last = 10; /* the hop's frames */

    enter(mode);
    rolls(rolled, rolled, rolled);
    record->frame = 1.0F;
    record->flags |= ENEMY_BLENDING;
    record->blend_speed = 0.0F;
    step();
    CHECK_FLOAT(record->frame, 1.0F);
    CHECK_INT(draws, 1);
    record->flags &= ~ENEMY_BLENDING;
    step();
    CHECK_NEAR(record->frame, 1.0F + rate, 0.0001F);
    CHECK_INT(work.mode, mode);
    record->frame = (Float)last - rate - 0.01F;
    step();
    CHECK_INT(work.mode, mode);
    CHECK_INT(puff_count, 0);
    record->frame = just_before((Float)last, rate);
    record->next_action = NULL;
    step();
    CHECK_FLOAT(record->frame, 9.9F);
    CHECK_INT(record->last_mode, mode);
    CHECK_INT(work.tick, ticks);
    CHECK_INT(TASK_TIMER(&work), 1);
    TASK_TIMER(&work) = 0;
    check_mode(to, action, speed, frame);
}

TEST(a_saru_hops)
{
    check_play(SARU_HOP, 0.45F, UNIT / 2, SARU_WAIT, 25, &saru_hop_action, 0.1F,
               3.0F);
    CHECK_INT(puff_count, 8);
    enter(SARU_HOP);
    place(&players[0].pos, 21.0F, 0.0F, 0.0F);
    step();
    CHECK_INT(work.mode, SARU_TURN_BACK);
    CHECK_FLOAT(record->frame, 0.0F);
}

TEST(a_saru_fidgets)
{
    check_play(SARU_FIDGET, 0.28F, UNIT / 2, SARU_WAIT, 30, &saru_hop_action,
               0.085F, 3.0F);
    CHECK_INT(puff_count, 0);
}

TEST(a_saru_turns)
{
    check_play(SARU_TURN_ON, 0.45F, UNIT / 2, SARU_WALK_ON, 25,
               &saru_walk_action, 0.3F, 0.0F);
    CHECK_INT(puff_count, 8);
    CHECK_INT(work.ang.y, 3 * 0x400);
    check_play(SARU_TURN_BACK, 0.45F, UNIT / 2, SARU_WALK_BACK, 25,
               &saru_walk_action, 0.3F, 0.0F);
    CHECK_INT(puff_count, 8);
    CHECK_INT((Sint16)work.ang.y, -3 * 0x400);
    work.mode = SARU_TURN_ON;
    record->flags &= ~ENEMY_BLENDING;
    record->frame = 0.0F;
    work.ang.y = 0x4100;
    step();
    CHECK_INT(work.ang.y, 0x4000);
    work.mode = SARU_TURN_BACK;
    work.ang.y = 0xc100;
    step();
    CHECK_INT((Uint16)work.ang.y, 0xc000);
}

/* what a saru does as it has turned to the player, by where that stands */
static void after_face(Float x, Float y, int rolled)
{
    Uint16 hit = work.flags & SARU_HIT_PLAYER;
    int arms = work.submode;

    enter(SARU_FACE);
    work.flags |= hit;
    work.submode = (Sint8)arms;
    rolls(rolled, rolled, rolled);
    place(&players[0].pos, 20.0F + x, y, 0.0F);
    record->frame = just_before(10.0F, 0.45F);
    record->next_frame = 7.0F;
    saru_face(&work, record);
    CHECK_FLOAT(record->frame, 9.9F);
    CHECK_INT(draws, 1);
    CHECK_INT(puff_count, 8);
    CHECK_INT(record->last_mode, SARU_FACE);
    puff_count = 0;
}

TEST(a_saru_faces_the_player)
{
    enter(SARU_FACE);
    work.ang.x = 0x1000;
    place(&players[0].pos, 20.0F, 0.0F, -100.0F);
    step();
    CHECK_INT(work.ang.y, 0x400);
    CHECK_NEAR(record->frame, 0.45F, 0.0001F);
    CHECK_INT(draws, 1);
    work.ang.y = 0x2f00;
    step();
    CHECK_NEAR(work.ang.y, 0x3000, 1);
    record->flags |= ENEMY_BLENDING;
    record->blend_speed = 0.0F;
    work.ang.y = 0;
    step();
    CHECK_INT(work.ang.y, 0);
    puff_count = 0;
    work.submode = SARU_BOMB;
    /* the draw has moved the blend on once */
    after_face(149.9F, 0.0F, 0);
    check_mode(SARU_THROW, &saru_throw_action, 0.085F, 0.0F);
    CHECK_INT(work.flags & SARU_HOLDING, SARU_HOLDING);
    CHECK_NEAR(record->blend, 0.085F, 0.0001F);
    after_face(150.0F, 0.0F, UNIT / 2);
    check_mode(SARU_FIDGET, &saru_fidget_action, 0.085F, 0.0F);
    CHECK_INT(work.flags & SARU_HOLDING, 0);
    after_face(150.0F, 0.0F, UNIT / 2 + 1);
    check_mode(SARU_HOP, &saru_hop_action, 0.3F, 0.0F);
    after_face(100.0F, 59.9F, 0);
    CHECK_INT(work.mode, SARU_THROW);
    after_face(100.0F, 60.0F, 0);
    CHECK_INT(work.mode, SARU_FIDGET);
    after_face(100.0F, -60.0F, 0);
    CHECK_INT(work.mode, SARU_FIDGET);
    work.submode = SARU_TOGEBALL;
    after_face(100.0F, 0.0F, 0);
    CHECK_INT(work.mode, SARU_THROW);
    work.submode = SARU_UNARMED;
    after_face(100.0F, 0.0F, 0);
    CHECK_INT(work.mode, SARU_FIDGET);
    work.submode = SARU_BOMB;
    work.flags |= SARU_HIT_PLAYER;
    after_face(100.0F, 0.0F, UNIT / 2);
    check_mode(SARU_CHEER, &saru_flip_action, 0.085F, 0.0F);
    after_face(100.0F, 0.0F, UNIT / 2 + 1);
    check_mode(SARU_CHEER, &saru_jump_action, 0.085F, 0.0F);
}

TEST(a_saru_walks)
{
    int back;

    for (back = 0; back < 2; back++) {
        int mode = back ? SARU_WALK_BACK : SARU_WALK_ON;
        int turn = back ? -453 : 453; /* 1 over the circle's radius and 3 */
        Float rate = back ? 1.2F : 0.8F;

        enter(mode);
        record->action = &saru_walk_action;
        record->heading = 0x8000;
        record->phase = 0x4000;
        record->flags |= ENEMY_BLENDING;
        record->blend_speed = 0.0F;
        step();
        CHECK_INT(work.ang.x, 0);
        CHECK_INT(draws, 1);
        record->flags &= ~ENEMY_BLENDING;
        step();
        CHECK_NEAR(work.ang.x, turn, 1);
        check_point(&work.pos, 20.0F * njCos(turn), 0.0F, -20.0F * njSin(turn));
        CHECK_FLOAT(LIFT(record), back ? 7.0F : 6.0F);
        CHECK_INT(record->phase, back ? 0x49a8 : 0x4670);
        CHECK_NEAR(record->frame, rate, 0.0001F);
        record->phase = 0xc000;
        step();
        CHECK_FLOAT(LIFT(record), back ? 7.0F : 6.0F);
        CHECK_INT(puff_count, 0);
        /* each stride ends in dust */
        record->frame = 11.5F;
        step();
        CHECK_NEAR(record->frame, rate - 0.5F, 0.0001F);
        CHECK_INT(record->phase, 0);
        CHECK_INT(puff_count, 8);
        CHECK_INT(sounds, back);
        CHECK_INT(work.mode, mode);
        if (back) {
            CHECK_INT(sound_last, SE_LAND);
            check_point(&sound_at, work.pos.x, 0.0F, work.pos.z);
        }
        /* it stops once it tires, or is there */
        TASK_TIMER(&work) = 100;
        record->frame = 11.5F;
        step();
        CHECK_INT(work.mode, mode);
        record->frame = 11.5F;
        rolls(UNIT / 2, UNIT / 2, UNIT / 2);
        step();
        CHECK_INT(record->last_mode, mode);
        CHECK_INT(TASK_TIMER(&work), 1);
        TASK_TIMER(&work) = 0;
        check_mode(SARU_FACE, &saru_hop_action, 0.1F, 0.0F);
        CHECK_INT(work.tick, 20);
        enter(mode);
        record->action = &saru_walk_action;
        record->frame = 11.5F;
        record->heading = turn + 0x1002;
        step();
        CHECK_INT(work.mode, mode);
        record->heading = work.ang.x + turn - 0xffe;
        record->frame = 11.5F;
        step();
        CHECK_INT(work.mode, SARU_FACE);
        /* or meets the player */
        enter(mode);
        record->action = &saru_walk_action;
        record->frame = 11.5F;
        TASK_TIMER(&work) = 121;
        place(&players[0].pos, 21.0F, 0.0F, 0.0F);
        step();
        CHECK_INT(work.mode, SARU_TURN_BACK);
        CHECK_NEAR(record->blend_speed, 0.5F, 0.0001F);
    }
}

TEST(a_saru_cheers)
{
    enter(SARU_CHEER);
    record->flags |= ENEMY_BLENDING;
    record->blend_speed = 0.0F;
    step();
    CHECK_FLOAT(record->frame, 0.0F);
    record->flags &= ~ENEMY_BLENDING;
    step();
    CHECK_NEAR(record->frame, 0.4F, 0.0001F);
    CHECK_INT(draws, 1);
    CHECK_INT(puff_count, 0);
    record->frame = 9.7F;
    rolls(UNIT / 2, UNIT / 2, 0);
    step();
    CHECK_NEAR(record->frame, 0.1F, 0.0001F);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_CHEER);
    CHECK_INT(work.mode, SARU_CHEER);
    CHECK_INT(puff_count, 8);
    record->frame = 9.7F;
    rolls(UNIT / 2 - 1, UNIT / 2, 0);
    step();
    CHECK_INT(sounds, 1);
    CHECK_FLOAT(record->frame, 9.9F);
    CHECK_INT(work.tick, 15);
    CHECK_INT(record->last_mode, SARU_CHEER);
    TASK_TIMER(&work) = 0;
    check_mode(SARU_WAIT, &saru_hop_action, 0.1F, 3.0F);
}

TEST(a_saru_throws)
{
    enter(SARU_THROW);
    record->action = &saru_throw_action;
    record->flags |= ENEMY_BLENDING;
    record->blend_speed = 0.0F;
    step();
    CHECK_FLOAT(record->frame, 0.0F);
    record->flags &= ~ENEMY_BLENDING;
    step();
    CHECK_NEAR(record->frame, 0.3F, 0.0001F);
    CHECK_INT(draws, 1);
    record->frame = 13.69F;
    step();
    CHECK_INT(work.mode, SARU_THROW);
    CHECK_INT(sounds, 0);
    step();
    CHECK_FLOAT(record->frame, 12.0F);
    CHECK_INT(work.tick, 100);
    CHECK_INT(record->last_mode, SARU_THROW);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_THROW);
    CHECK_FLOAT(sound_at.x, 20.0F);
    TASK_TIMER(&work) = 0;
    check_mode(SARU_WAIT, &saru_hop_action, 0.07F, 3.0F);
}

TEST(how_long_a_saru_gloats)
{
    enter(SARU_WAIT);
    work.tick = 99;
    work.flags |= SARU_HIT_PLAYER;
    VARS(&work)->since_hit = 600;
    step();
    CHECK_INT(work.flags & SARU_HIT_PLAYER, SARU_HIT_PLAYER);
    CHECK_INT(VARS(&work)->since_hit, 601);
    step();
    CHECK_INT(work.flags & SARU_HIT_PLAYER, 0);
}

TEST(a_saru_is_beaten)
{
    static const int modes[10] = {
        SARU_WAIT,      SARU_HOP,       SARU_FIDGET, SARU_TURN_ON, SARU_WALK_ON,
        SARU_TURN_BACK, SARU_WALK_BACK, SARU_FACE,   SARU_CHEER,   SARU_THROW};
    int i;

    for (i = 0; i < 10; i++) {
        enter(modes[i]);
        work.tick = 99;
        record->heading = 0x8000;
        hit_by(COLLISION_PLAYER);
        self.work->collision->owner = &self;
        collision.flags |= COLLISION_HIT;
        work.vars.b[1] = 9;
        step();
        CHECK_INT(work.mode, SARU_BREAK);
        CHECK_INT(work.vars.b[1], 0);
        CHECK_INT(work.vars.b[2], 1);
#ifdef SA_US
        /* the US release asks twice after each mode, and once more in the
         * wait, and pays for each */
        CHECK_INT(points, modes[i] == SARU_WAIT ? 30 : 20);
#else
        CHECK_INT(points, 10);
#endif
    }
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    made = 0;
    step();
    CHECK_INT(explosions, 1);
    check_point(&explosion_at, 1.0F, 7.0F, 3.0F);
    CHECK_FLOAT(explosion_scale, 1.4F);
    CHECK_INT(animals, 1);
    CHECK_INT(animal_kind, 3);
    check_point(&animal_at, 1.0F, 17.0F, 3.0F);
    CHECK_INT(made, 8 + DEBRIS_COUNT);
    CHECK_INT(piece_taken, 5);
    CHECK_INT(kills, 1);
    CHECK_INT(registers, 0);
}

TEST(a_saru_not_hit)
{
    enter(SARU_WAIT);
    work.tick = 99;
    hit_by(COLLISION_PLAYER);
    work.flags &= ~COLLISION_DAMAGED;
    collision.flags |= COLLISION_HIT;
    step();
    CHECK_INT(work.mode, SARU_WAIT);
    work.flags |= COLLISION_DAMAGED;
    collision.flags &= ~COLLISION_HIT;
    saru_take_hit(&work, record);
    CHECK_INT(work.mode, SARU_WAIT);
#ifdef SA_US
    step(); /* the second test asks for no touch */
    CHECK_INT(work.mode, SARU_BREAK);
    CHECK_INT(points, 10);
#endif
    enter(99);
    step();
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(draws, 0);
}

/* what it throws */
#define BOMB (&tasks[0])
#define OF_BOMB (&works[0])
#define BOMB_RECORD LOCKON_TARGET(&tasks[0])

/* a bomb or a ball at (1, 2, 3), high in the air and still */
static void bomb(int arms, int mode)
{
    start();
    task_create_child(TASK_WORK, saru_bomb_start, &self);
    OF_BOMB->submode = (Sint8)arms;
    BOMB->step(BOMB);
    OF_BOMB->mode = (Sint8)mode;
    place(&OF_BOMB->pos, 1.0F, 2.0F, 3.0F);
    place(&BOMB_RECORD->motion.speed, 0.0F, 0.0F, 0.0F);
    draws = registers = 0;
}

static void step_bomb(void)
{
    draws = registers = puff_count = spark_count = 0;
    BOMB->step(BOMB);
}

TEST(a_bomb_starts)
{
    int arms;

    for (arms = SARU_BOMB; arms <= SARU_TOGEBALL; arms++) {
        start();
        rolls(UNIT / 4, UNIT / 2, 0);
        place(&players[0].pos, 70.0F, 0.0F, 0.0F);
        task_create_child(TASK_WORK, saru_bomb_start, &self);
        OF_BOMB->submode = (Sint8)arms;
        OF_BOMB->ang.x = 0x3000;
        OF_BOMB->ang.y = 0x1000;
        OF_BOMB->flags = BOMB_WAS_HELD;
        BOMB->step(BOMB);
        CHECK_INT(OF_BOMB->collision->kind, COLLISION_ENEMY);
        CHECK_INT(OF_BOMB->collision->count, 3);
        CHECK_FLOAT(OF_BOMB->collision->radius, 40.0F);
        CHECK_INT(OF_BOMB->collision->flags, 0);
        CHECK_INT(OF_BOMB->collision->shapes[0].flags & SHAPE_OFF,
                  arms == SARU_BOMB ? 0 : SHAPE_OFF);
        CHECK_INT(OF_BOMB->collision->shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
        CHECK_INT(carried, CARRY_KIND_SMALL);
        CHECK_INT(OF_BOMB->flags & BOMB_WAS_HELD, 0);
        /* by how far the player is */
        check_point(&BOMB_RECORD->motion.speed, 0.0F, 2.0F, -0.65F);
        check_point(&OF_BOMB->scl, 1.0F, 1.0F, 0.0F);
        CHECK_FLOAT(FUSE(BOMB_RECORD), 1.0F);
        CHECK_NEAR(OF_BOMB->ang.x, 0x4000, 1);
        CHECK_NEAR(OF_BOMB->ang.z, 0x8000, 1);
        CHECK_INT(BOMB_RECORD->aim_y, 0x1000);
        CHECK_INT(BOMB_RECORD->turn_speed, 0xe0);
        CHECK_FLOAT(BOMB_RECORD->top, 3.0F);
        CHECK_FLOAT(BOMB_RECORD->radius, 3.0F);
        CHECK_FLOAT(BOMB_RECORD->bottom, -3.0F);
        CHECK_FLOAT(BOMB_RECORD->wall_bounce, 0.7F);
        CHECK_FLOAT(BOMB_RECORD->floor_bounce, 0.68F);
        CHECK_FLOAT(BOMB_RECORD->friction, 0.5F);
        CHECK_FLOAT(BOMB_RECORD->unk_c4, 0.7F);
        CHECK_FLOAT(BOMB_RECORD->shadow_size, 0.7F);
        CHECK_FLOAT(BOMB_RECORD->shadow_ratio, 1.0F);
        CHECK_INT(BOMB_RECORD->flags & ENEMY_SHADOW, ENEMY_SHADOW);
        CHECK_PTR(BOMB->step, saru_bomb_step);
        CHECK_PTR(BOMB->destructor, saru_bomb_destroy);
#ifdef SA_US
        CHECK_PTR(BOMB->draw, saru_bomb_draw_task);
#endif
        BOMB->destructor(BOMB);
    }
    start();
    place(&players[0].pos, 20.0F + 100.0F, 0.0F, 0.0F);
    task_create_child(TASK_WORK, saru_bomb_start, &self);
    BOMB->step(BOMB);
    check_point(&BOMB_RECORD->motion.speed, 1.2F, 2.0F, 0.0F);
}

TEST(a_bomb_flies)
{
    bomb(SARU_BOMB, BOMB_FLY);
    place(&BOMB_RECORD->motion.speed, 1.0F, 1.0F, 2.0F);
    BOMB_RECORD->motion.accel.y = 0.5F;
    BOMB_RECORD->motion.accel.x = 0.5F;
    step_bomb();
    check_point(&BOMB_RECORD->motion.speed, 1.0F, 1.44F, 2.0F);
    check_point(&OF_BOMB->pos, 2.0F, 3.44F, 5.0F);
    check_point(&BOMB_RECORD->motion.accel, 0.0F, 0.0F, 0.0F);
    CHECK_INT(draws, 3);
    CHECK_INT(registers, 1);
    CHECK_INT(TASK_TIMER(OF_BOMB), 1);
    CHECK_INT(OF_BOMB->tick, 1);
    /* nothing touches it at first */
    OF_BOMB->flags |= COLLISION_DAMAGED;
    TASK_TIMER(OF_BOMB) = 20;
    step_bomb();
    CHECK_INT(OF_BOMB->mode, BOMB_FLY);
    step_bomb();
    CHECK_INT(OF_BOMB->mode, BOMB_BLAST);
    bomb(SARU_BOMB, BOMB_FLY);
    TASK_TIMER(OF_BOMB) = 120;
    step_bomb();
    CHECK_INT(OF_BOMB->mode, BOMB_FLY);
    step_bomb();
    CHECK_INT(OF_BOMB->mode, BOMB_LIE);
    CHECK_INT(BOMB_RECORD->last_mode, BOMB_FLY);
    CHECK_INT(OF_BOMB->submode, 15);
    CHECK_INT(TASK_TIMER(OF_BOMB), 1);
    edit_mode = 1;
    step_bomb();
    CHECK_INT(draws, 0);
    CHECK_INT(TASK_TIMER(OF_BOMB), 1);
}

TEST(how_a_bomb_draws)
{
    bomb(SARU_BOMB, BOMB_FLY);
    place(&OF_BOMB->scl, 0.5F, 1.5F, 0.0F);
    material[0] = 9.0F;
    rolls(0, UNIT / 2, UNIT / 4);
    saru_bomb_draw(OF_BOMB, BOMB_RECORD);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &saru_bomb_model);
    CHECK_PTR(drawn[0].texlist, &e_bomb_texlist);
    CHECK_FLOAT(drawn[0].material[0], 0.0F);
    check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
    check_point(&drawn[0].x, 0.5F, 0.0F, 0.0F);
    check_point(&drawn[0].y, 0.0F, 1.5F, 0.0F);
    check_point(&drawn[0].z, 0.0F, 0.0F, 0.5F);
    CHECK_PTR(drawn[1].what, &saru_bomb_fuse_model);
    check_point(&drawn[1].at, 1.0F, 2.0F + 3.45F, 3.0F);
    check_point(&drawn[1].y, 0.0F, 1.875F, 0.0F);
    check_point(&drawn[1].x, 0.5F, 0.0F, 0.0F);
    CHECK_NEAR(FUSE(BOMB_RECORD), 0.997F, 0.0001F);
    CHECK_FLOAT(view_radius, 20.0F);
    CHECK(OF_BOMB->scl.y != 1.5F);
    CHECK_INT(spark_count, 1);
    check_point(&sparks[0].pos, 1.0F, 2.0F + 2.4925F + 2.3F, 3.0F);
    check_point(&sparks[0].speed, 0.6F, 0.63F, 0.3F);
    CHECK_INT(puff_count, 0);
    CHECK_INT(_stack_size_, DEPTH);
    /* on the ground */
    BOMB_RECORD->flags |= ENEMY_ON_GROUND;
    BOMB_RECORD->motion.speed.y = 0.3F;
    saru_bomb_draw(OF_BOMB, BOMB_RECORD);
    CHECK_INT(puff_count, 0);
    BOMB_RECORD->motion.speed.y = -0.31F;
    saru_bomb_draw(OF_BOMB, BOMB_RECORD);
    CHECK_INT(puff_count, 8);
    CHECK_FLOAT(BOMB_RECORD->scale_speed, 0.4F);
    in_view = FALSE;
    draws = 0;
    saru_bomb_draw(OF_BOMB, BOMB_RECORD);
    CHECK_INT(draws, 0);
}

static void check_exploded(int from)
{
    CHECK_INT(OF_BOMB->mode, BOMB_BLAST);
    CHECK_INT(BOMB_RECORD->last_mode, from);
    CHECK_FLOAT(OF_BOMB->scl.x, 5.0F);
    CHECK_FLOAT(OF_BOMB->scl.y, 0.0F);
    CHECK_INT(explosions, 1);
    check_point(&explosion_at, 1.0F, 5.0F, 3.0F);
    CHECK_FLOAT(explosion_scale, 4.0F);
    CHECK_INT(OF_BOMB->collision->shapes[1].flags & SHAPE_OFF, 0);
    CHECK_INT(OF_BOMB->collision->shapes[0].flags & SHAPE_OFF, SHAPE_OFF);
    CHECK_INT(made, 2);
    CHECK_PTR(tasks[1].step, saru_blast_step);
    check_point(&works[1].pos, 1.0F, 2.0F, 3.0F);
#ifdef SA_US
    CHECK_PTR(tasks[1].draw, saru_blast_draw);
#endif
}

TEST(how_a_ball_draws)
{
    bomb(SARU_TOGEBALL, BOMB_FLY);
    place(&OF_BOMB->scl, 0.5F, 1.5F, 0.0F);
    material[0] = 9.0F;
    saru_bomb_draw(OF_BOMB, BOMB_RECORD);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &togeball_object);
    CHECK_PTR(drawn[0].texlist, &togeball_togeball_texlist);
    CHECK_FLOAT(drawn[0].material[0], 0.0F);
    check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
    check_point(&drawn[0].x, 0.5F, 0.0F, 0.0F);
    check_point(&drawn[0].y, 0.0F, 1.5F, 0.0F);
    check_point(&drawn[0].z, 0.0F, 0.0F, 0.5F);
    CHECK_INT(spark_count, 0);
    CHECK_INT(explosions, 0);
    CHECK_INT(_stack_size_, DEPTH);
    BOMB_RECORD->flags |= ENEMY_ON_GROUND;
    TASK_TIMER(OF_BOMB) = 9;
    saru_bomb_draw(OF_BOMB, BOMB_RECORD);
    check_exploded(BOMB_FLY);
    CHECK_INT(TASK_TIMER(OF_BOMB), 0);
    CHECK_INT(draws, 2);
}

/* a step after the first draws for the split frame's second picture, still */
TEST(the_second_picture_of_a_bomb)
{
    int arms;

    for (arms = SARU_BOMB; arms <= SARU_TOGEBALL; arms++) {
        bomb(arms, BOMB_FLY);
        place(&OF_BOMB->scl, 0.5F, 1.5F, 0.0F);
        FUSE(BOMB_RECORD) = 0.8F;
        BOMB_RECORD->flags |= ENEMY_ON_GROUND;
        frame_step = 1;
        saru_bomb_draw(OF_BOMB, BOMB_RECORD);
        CHECK_INT(draws, 0);
        CHECK_INT(untimed_begins, 0);
        frame_later_draws = TRUE;
        in_view_any = FALSE;
        saru_bomb_draw(OF_BOMB, BOMB_RECORD);
        CHECK_INT(draws, 0);
        CHECK_INT(untimed_begins, 1);
        CHECK_INT(untimed, 0);
        in_view_any = TRUE;
        in_view = FALSE;
        material[0] = 9.0F;
        saru_bomb_draw(OF_BOMB, BOMB_RECORD);
        CHECK_INT(untimed, 0);
        CHECK_INT(draws, arms == SARU_BOMB ? 2 : 1);
        CHECK_PTR(drawn[0].what, arms == SARU_BOMB
                                     ? (const void *)&saru_bomb_model
                                     : (const void *)&togeball_object);
        CHECK_PTR(drawn[0].texlist, arms == SARU_BOMB
                                        ? &e_bomb_texlist
                                        : &togeball_togeball_texlist);
        CHECK_FLOAT(drawn[0].material[0], 0.0F);
        CHECK_FLOAT(view_radius, 20.0F);
        check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
        check_point(&drawn[0].x, 0.5F, 0.0F, 0.0F);
        check_point(&drawn[0].y, 0.0F, 1.5F, 0.0F);
        check_point(&drawn[0].z, 0.0F, 0.0F, 0.5F);
        if (arms == SARU_BOMB) {
            CHECK_PTR(drawn[1].what, &saru_bomb_fuse_model);
            check_point(&drawn[1].at, 1.0F, 5.45F, 3.0F);
            check_point(&drawn[1].y, 0.0F, 1.5F, 0.0F);
        }
        CHECK_FLOAT(OF_BOMB->scl.y, 1.5F);
        CHECK_FLOAT(FUSE(BOMB_RECORD), 0.8F);
        CHECK_INT(spark_count, 0);
        CHECK_INT(explosions, 0);
        CHECK_INT(_stack_size_, DEPTH);
        OF_BOMB->mode = BOMB_BLAST;
        draws = 0;
        saru_bomb_draw(OF_BOMB, BOMB_RECORD);
        CHECK_INT(draws, 0);
    }
}

/* a bomb with flags, touching a record of one kind */
static void touch(int arms, Uint16 flags, int kind)
{
    bomb(arms, BOMB_LIE);
    hit_task_by(OF_BOMB, kind);
    OF_BOMB->flags = flags;
    saru_bomb_touch(OF_BOMB, BOMB_RECORD);
}

TEST(what_sets_a_bomb_off)
{
    touch(SARU_TOGEBALL, 0, COLLISION_ITEM);
    CHECK_INT(OF_BOMB->mode, BOMB_LIE);
    touch(SARU_TOGEBALL, CARRY_GROUND, COLLISION_PLAYER);
    check_exploded(BOMB_LIE);
    touch(SARU_TOGEBALL, COLLISION_TOUCHING, COLLISION_PLAYER);
    check_exploded(BOMB_LIE);
    touch(SARU_BOMB, CARRY_GROUND | COLLISION_TOUCHING, COLLISION_ENEMY);
    CHECK_INT(OF_BOMB->mode, BOMB_LIE);
    touch(SARU_BOMB, COLLISION_DAMAGED, COLLISION_PLAYER);
    check_exploded(BOMB_LIE);
    /* once a player has held it */
    touch(SARU_BOMB, BOMB_WAS_HELD, COLLISION_ITEM);
    CHECK_INT(OF_BOMB->mode, BOMB_LIE);
    touch(SARU_BOMB, BOMB_WAS_HELD | COLLISION_TOUCHING, COLLISION_PLAYER);
    CHECK_INT(OF_BOMB->mode, BOMB_LIE);
    touch(SARU_BOMB, BOMB_WAS_HELD | COLLISION_TOUCHING, COLLISION_ITEM);
    check_exploded(BOMB_LIE);
    touch(SARU_BOMB, BOMB_WAS_HELD | COLLISION_TOUCHING, COLLISION_ENEMY);
    check_exploded(BOMB_LIE);
    /* a lying bomb whose blink gap has come down to 1 goes off as a ball
     * does, a bug the source knows */
    touch(2, COLLISION_TOUCHING, COLLISION_PLAYER);
    CHECK_INT(OF_BOMB->mode, BOMB_LIE);
    touch(1, COLLISION_TOUCHING, COLLISION_PLAYER);
    CHECK_INT(OF_BOMB->mode, BOMB_BLAST);
}

TEST(how_a_lying_bomb_draws)
{
    bomb(SARU_BOMB, BOMB_LIE);
    OF_BOMB->submode = 15;
    OF_BOMB->tick = 15;
    OF_BOMB->scl.y = 7.0F;
    material[0] = 9.0F;
    rolls(0, UNIT / 2, UNIT / 4);
    saru_bomb_draw_lying(OF_BOMB, BOMB_RECORD);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &saru_bomb_model);
    CHECK_PTR(drawn[0].texlist, &e_bomb_texlist);
    CHECK_FLOAT(drawn[0].material[0], 0.0F);
    check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
    check_point(&drawn[0].y, 0.0F, 1.0F, 0.0F);
    CHECK_PTR(drawn[1].what, &saru_bomb_fuse_model);
    check_point(&drawn[1].at, 1.0F, 4.3F, 3.0F);
    check_point(&drawn[1].y, 0.0F, 1.25F, 0.0F);
    check_point(&drawn[1].x, 1.0F, 0.0F, 0.0F);
    CHECK_NEAR(FUSE(BOMB_RECORD), 0.997F, 0.0001F);
    check_point(&sparks[0].pos, 1.0F, 2.0F + 2.4925F + 2.3F, 3.0F);
    check_point(&sparks[0].speed, 0.6F, 0.63F, 0.3F);
    CHECK_INT(OF_BOMB->submode, 15);
    /* it blinks, faster and faster */
    OF_BOMB->tick = 16;
    FUSE(BOMB_RECORD) = 0.002F;
    saru_bomb_draw_lying(OF_BOMB, BOMB_RECORD);
    CHECK_INT(draws, 2);
    CHECK_INT(OF_BOMB->tick, 0);
    CHECK_INT(OF_BOMB->submode, 14);
    CHECK_FLOAT(FUSE(BOMB_RECORD), 0.0F);
    CHECK_INT(spark_count, 2);
    CHECK_FLOAT(material[0], 0.0F);
    CHECK_FLOAT(material[1], 0.0F);
    OF_BOMB->submode = 0;
    OF_BOMB->tick = 1;
    saru_bomb_draw_lying(OF_BOMB, BOMB_RECORD);
    CHECK_INT(OF_BOMB->submode, 0);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(a_bomb_lies)
{
    bomb(SARU_BOMB, BOMB_LIE);
    OF_BOMB->submode = 15;
    step_bomb(); /* off the ground, it falls */
    CHECK_NEAR(OF_BOMB->pos.y, 1.94F, 0.0001F);
    CHECK_INT(draws, 3);
    BOMB_RECORD->flags |= ENEMY_ON_GROUND;
    place(&BOMB_RECORD->motion.speed, 0.0F, 0.0F, 0.049F);
    step_bomb();
    CHECK_NEAR(OF_BOMB->pos.y, 1.94F, 0.0001F);
    CHECK_INT(draws, 2);
    BOMB_RECORD->motion.speed.z = 0.05F;
    step_bomb();
    CHECK_NEAR(OF_BOMB->pos.y, 1.88F, 0.0001F);
    /* a player holds it */
    TASK_TIMER(OF_BOMB) = 7;
    OF_BOMB->tick = 3;
    OF_BOMB->flags |= CARRY_HELD;
    step_bomb();
    CHECK_NEAR(OF_BOMB->pos.y, 1.88F, 0.0001F);
    CHECK_INT(registers, 0);
    CHECK_INT(TASK_TIMER(OF_BOMB), 7);
    CHECK_INT(OF_BOMB->tick, 3);
    CHECK_INT(OF_BOMB->flags & BOMB_WAS_HELD, BOMB_WAS_HELD);
    TASK_TIMER(OF_BOMB) = 150;
    place(&OF_BOMB->pos, 1.0F, 2.0F, 3.0F);
    step_bomb();
    CHECK_INT(OF_BOMB->mode, BOMB_LIE);
    TASK_TIMER(OF_BOMB) = 151;
    step_bomb();
    check_exploded(BOMB_LIE);
}

TEST(a_bomb_goes_off)
{
    int i;

    bomb(SARU_BOMB, BOMB_LIE);
    BOMB_EXPLODE(OF_BOMB, BOMB_RECORD);
    OF_BOMB->ang.y = 0;
    for (i = 0; OF_BOMB->mode == BOMB_BLAST; i++) {
        CHECK(i < 99);
        step_bomb();
        CHECK_INT(OF_BOMB->ang.y, (i + 1) * 0x100);
        CHECK_FLOAT(OF_BOMB->scl.x, i < 20 ? 6.0F + i : 25.0F);
        CHECK_FLOAT(OF_BOMB->collision->shapes[1].radius, OF_BOMB->scl.x);
        CHECK_INT(registers, 1);
        CHECK_FLOAT(material[0], 0.0F);
        CHECK_FLOAT(material[1], 0.0F);
    }
    CHECK_NEAR(i, 41, 1);
    CHECK_INT(OF_BOMB->mode, BOMB_END);
    CHECK_INT(BOMB_RECORD->last_mode, BOMB_BLAST);
    CHECK_INT(kills, 0);
    CHECK_INT(work.flags & SARU_HIT_PLAYER, 0);
    step_bomb();
    CHECK_INT(kills, 1);
}

TEST(a_blast_that_hits)
{
    static const int kinds[3] = {-1, COLLISION_ITEM, COLLISION_PLAYER};
    int i;

    for (i = 0; i < 3; i++) {
        bomb(SARU_BOMB, BOMB_BLAST);
        if (kinds[i] >= 0) {
            hit_task_by(OF_BOMB, kinds[i]);
        }
        VARS(&work)->since_hit = 9;
        step_bomb();
        CHECK_INT(work.flags & (SARU_HIT_PLAYER | SARU_HIT_NEW),
                  i == 2 ? SARU_HIT_PLAYER | SARU_HIT_NEW : 0);
        CHECK_INT(VARS(&work)->since_hit, i == 2 ? 0 : 9);
    }
    bomb(SARU_BOMB, 9);
    step_bomb();
    CHECK_INT(registers, 1);
}

#ifdef SA_US
/* a paused stage draws the bomb by the same functions, which also move it
 * on: its fuse burns and its blast grows */
TEST(a_bomb_draws_while_paused)
{
    bomb(SARU_BOMB, BOMB_FLY);
    BOMB->draw(BOMB);
    CHECK_INT(draws, 2);
    OF_BOMB->mode = BOMB_LIE;
    OF_BOMB->submode = 15;
    BOMB->draw(BOMB);
    CHECK_INT(draws, 4);
    CHECK_NEAR(FUSE(BOMB_RECORD), 0.994F, 0.0001F);
    OF_BOMB->mode = BOMB_BLAST;
    OF_BOMB->scl.x = 5.0F;
    BOMB->draw(BOMB);
    CHECK_FLOAT(OF_BOMB->scl.x, 6.0F);
    OF_BOMB->mode = BOMB_END;
    BOMB->draw(BOMB);
    CHECK_INT(draws, 4);
    CHECK_FLOAT(OF_BOMB->scl.x, 6.0F);
}
#endif

TEST(the_blasts_dome)
{
    struct task *blast = &tasks[0];
    struct task_work *of = &works[0];
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    Float size = 2.0F, growth = 4.0F, alpha = 1.0F;
    int i;

    start();
    saru_blast_create(&pos);
    check_point(&of->pos, 1.0F, 2.0F, 3.0F);
    of->ang.y = 0x4000;
    blast->step(blast);
    CHECK_INT(domes_ready, 1);
    CHECK_INT(of->mode, BLAST_GROW);
    CHECK_INT(TASK_TIMER(of), 60);
    for (i = 0;; i++) {
        CHECK_INT(draws, 1);
        CHECK_PTR(drawn[0].what, &blast_dome_texlist);
        CHECK_PTR(drawn[0].texlist, &blast_dome_texlist);
        check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
        check_point(&drawn[0].x, 0.0F, 0.0F, -size);
        check_point(&drawn[0].y, 0.0F, size, 0.0F);
        CHECK_INT(dome_scroll, i * 10);
        CHECK_NEAR(dome_blend, alpha, 0.0001F);
        CHECK_NEAR(dome_alpha, alpha, 0.0001F);
        CHECK_INT(registers, 1);
        CHECK_INT(_stack_size_, DEPTH);
#ifdef SA_US
        dome_scroll = 0;
        dome_blend = dome_alpha = 0.0F;
        blast->draw(blast);
        CHECK_INT(draws, 2);
        CHECK_PTR(drawn[1].texlist, &blast_dome_texlist);
        check_point(&drawn[1].at, 1.0F, 2.0F, 3.0F);
        check_point(&drawn[1].x, 0.0F, 0.0F, -size);
        check_point(&drawn[1].y, 0.0F, size, 0.0F);
        CHECK_INT(dome_scroll, i * 10);
        CHECK_NEAR(dome_blend, alpha, 0.0001F);
        CHECK_NEAR(dome_alpha, alpha, 0.0001F);
        CHECK_INT(_stack_size_, DEPTH);
#endif
        draws = registers = 0;
        if (i == 59) {
            break;
        }
        blast->step(blast);
        growth = (growth + 0.1F) * 0.8F;
        size += growth;
        if (59 - i < 30) {
            alpha -= 0.033F;
        }
    }
    CHECK_INT(TASK_TIMER(of), 1);
    blast->step(blast); /* its last, which draws once more */
    CHECK_INT(of->mode, BLAST_END);
    CHECK_INT(draws, 1);
    CHECK_INT(kills, 0);
    draws = 0;
    blast->step(blast);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 0);
#ifndef SA_US
    /* the US release writes to the task it didn't get */
    room = 0;
    saru_blast_create(&pos);
#endif
}

TEST(a_saru_in_the_editor)
{
    static const char *const notes[6] = {
        "-> POSITION    ",        "->             ",
        "-> 00STRONG FFWEAK&EME", "-> [+ NOCOLLI][- COLLI]",
        "-> [+ BOMB][- TOGE]",    "-> RADIUS      "};
    int i;

    start();
    edit_mode = 1;
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    work.ang.x = 0x4000;
    work.ang.y = 0x4000;
    step(); /* not under the cursor, it just stands */
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &saru_hop_action);
    CHECK_INT(line_count, 0);
    CHECK_INT(prints, 0);
    placing = TRUE;
    work.tick = 25;
    step();
    CHECK_INT(prints, 8);
    CHECK_INT(work.tick, 26);
    CHECK_INT(line_count, 32);
    for (i = 0; i < 32; i++) {
        check_point(&lines[i].from, 100.0F + (20.0F * njCos(i * 0x800)), 200.0F,
                    300.0F - (20.0F * njSin(i * 0x800)));
        check_point(&lines[i].to, 100.0F + (20.0F * njCos((i + 1) * 0x800)),
                    200.0F, 300.0F - (20.0F * njSin((i + 1) * 0x800)));
    }
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &saru_object);
    CHECK_PTR(drawn[0].texlist, &e_saru_texlist);
    check_point(&drawn[0].at, 100.0F, 200.0F, 280.0F);
    check_point(&drawn[0].x, 1.2F, 0.0F, 0.0F);
    CHECK_NEAR(drawn[0].x.z, 0.0F, 2.0e-5F);
    check_print(0, 8, 8, "<      >");
    check_print(1, 6, 9, "sclY >= 1000.0 DE BOMB NAGEMASEN");
    check_notes(2, notes);
    prints = 8;
    step();
    check_print(8, 8, 8, "< SARU >");
    CHECK_INT(prints, 15);
    work.tick = 50;
    step();
    CHECK_INT(work.tick, 51);
    step();
    CHECK_INT(work.tick, 0);
    CHECK_INT(registers, 0);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(just_at_a_range_from_home)
{
    int i;

    start();
    rolls(UNIT / 8, UNIT / 8, UNIT / 8);
    for (i = 0; i < 3; i++) {
        Float x = i == 0 ? 160.0F : i == 1 ? 100.0F : 40.0F;

        place(&players[0].pos, x, 0.0F, 0.0F);
        saru_choose_heading(&work, record);
        CHECK_INT(record->heading, (Angle)(atan2f(x, 0.0F) * ANGLE_PER_RADIAN) +
                                       (i == 2 ? 0x4000 : -0x4000));
    }
}

TEST(the_strongest_saru_never_stays)
{
    int i;

    for (i = 0; i < 2; i++) {
        enter(SARU_WAIT);
        WEAKNESS(&work) = 0;
        work.tick = 9;
        TASK_TIMER(&work) = 10;
        rolls(i * UNIT / 2, 0, 0);
        saru_wait(&work, record);
        CHECK_INT(work.mode, i ? SARU_TURN_ON : SARU_TURN_BACK);
    }
}

TEST(a_saru_throws_by_the_height_between)
{
    enter(SARU_FACE);
    work.pos.y = 50.0F;
    place(&players[0].pos, 120.0F, 50.0F, 0.0F);
    record->frame = 9.6F;
    saru_face(&work, record);
    CHECK_INT(work.mode, SARU_THROW);
}

/* one stride's end, on an action's last frame just come */
static void stride(int mode, int timer)
{
    enter(mode);
    record->action = &saru_walk_action;
    record->heading = 0x8000;
    record->frame = just_before(12.0F, mode == SARU_WALK_BACK ? 1.2F : 0.8F);
    TASK_TIMER(&work) = (Sint16)timer;
}

TEST(just_as_a_stride_ends)
{
    static const int modes[2] = {SARU_WALK_ON, SARU_WALK_BACK};
    int i;

    for (i = 0; i < 2; i++) {
        Angle ang;
        NJS_POINT3 at;

        stride(modes[i], 0);
        step();
        CHECK_FLOAT(record->frame, 0.0F);
        CHECK_INT(puff_count, 8);
        CHECK_INT(work.mode, modes[i]);
        ang = work.ang.x;
        at = work.pos;
        /* its heading is a sixteenth of a turn on */
        stride(modes[i], 0);
        record->heading = ang + 0x1000;
        step();
        CHECK_INT(work.mode, modes[i]);
        /* it tires, by no other player and by none just 25 off */
        stride(modes[i], 121);
        players[1].pos = at;
        player_work[1] = &players[1];
        step();
        CHECK_INT(work.mode, SARU_FACE);
        stride(modes[i], 121);
        players[0].pos = at;
        players[0].pos.y += 25.0F;
        step();
        CHECK_INT(work.mode, SARU_FACE);
    }
    enter(SARU_CHEER);
    record->frame = just_before(10.0F, 0.4F);
    step();
    CHECK_INT(puff_count, 8);
    enter(SARU_THROW);
    record->action = &saru_throw_action;
    record->frame = just_before(14.0F, 0.3F);
    step();
    CHECK_INT(work.mode, SARU_WAIT);
}

TEST(a_bombs_sparks_and_its_last_blink)
{
    int i;

    for (i = 0; i < 2; i++) {
        bomb(SARU_BOMB, i ? BOMB_LIE : BOMB_FLY);
        rolls(UNIT / 4, UNIT / 2, UNIT * 3 / 4);
        if (i) {
            saru_bomb_draw_lying(OF_BOMB, BOMB_RECORD);
        } else {
            saru_bomb_draw(OF_BOMB, BOMB_RECORD);
        }
        check_point(&sparks[0].speed, 0.3F, 0.63F, -0.3F);
    }
    OF_BOMB->submode = 1;
    OF_BOMB->tick = 2;
    saru_bomb_draw_lying(OF_BOMB, BOMB_RECORD);
    CHECK_INT(OF_BOMB->submode, 0);
    bomb(SARU_BOMB, BOMB_BLAST);
    OF_BOMB->scl.x = 25.0F;
    OF_BOMB->scl.y = just_before(-1.0F, -0.05F);
    step_bomb();
    CHECK_FLOAT(OF_BOMB->scl.y, -1.0F);
    CHECK_INT(OF_BOMB->mode, BOMB_BLAST);
}
