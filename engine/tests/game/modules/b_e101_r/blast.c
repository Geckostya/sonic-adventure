/* modules/b_e101_r/blast.c: the blast a beam sets off: how its ball grows,
 * swells and fades, whom it hurts, and its beams and puffs */
#include "check.h"

#include <ninja.h>

#include "b_e101_r/blast.c"

#include "system/frame.h"

#define OWN_TASK_KILL
#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define RECORD ((struct blast *)children[0].task.extra)

static NJS_MATRIX stack[16];
static _Alignas(16) Uint8 models[0xaacc + sizeof(NJS_OBJECT)];
static NJS_MODEL ball_model;
static NJS_MATERIAL ball_paint;
static NJS_POINT3 center;
static struct blast_params params;
static struct collision_work toucher;
static NJS_POINT3 beam_at, puff_at, draw_at[2], draw_up[2];
static Float beam_length, puff_scale, gray;
static int beams, puffs, scatters, draws, destroyed;

/* ---- the fakes ---------------------------------------------------------- */

void task_destroy(struct task *task)
{
    CHECK(task != NULL);
    destroyed++;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(work, task->work);
    return NULL;
}

void beam_create(NJS_POINT3 *pos, struct beam_params *beam)
{
    beam_at = *pos;
    beam_length = beam->length;
    CHECK_INT(beam->max_speed, 91);
    CHECK_INT(beam->time, 20);
    beams++;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    puff_at = *pos;
    puff_scale = scale;
    if (scale == 0.5F) {
        scatters++;
    } else {
        puffs++;
    }
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    CHECK_FLOAT(a, 1.0F);
    CHECK_FLOAT(r, g);
    CHECK_FLOAT(r, b);
    gray = r;
}

void njDrawObject(NJS_OBJECT *object)
{
    CHECK_PTR(object, models + 0xaacc);
    CHECK(draws < 2);
    draw_at[draws] = placed(0.0F, 0.0F, 0.0F);
    draw_up[draws++] = placed(1.0F, 1.0F, 0.0F);
}

static void begin(void)
{
    NJS_OBJECT ball;

    fight_begin();
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&ball, 0, sizeof ball);
    memset(&ball_paint, 0, sizeof ball_paint);
    ball_model.mats = &ball_paint;
    ball.model = &ball_model;
    memcpy(models + 0xaacc, &ball, sizeof ball);
    e101_r_models = models;
    frame_step = 0;
    beams = puffs = scatters = draws = destroyed = 0;
    center.x = 10.0F;
    center.y = 20.0F;
    center.z = 30.0F;
    params.pos = &center;
    params.flags = BLAST_COPY_POS | BLAST_HURTS;
    params.beam_start = 0;
    params.beam_end = 180;
    params.beam_length = 100.0F;
    params.beam_speed = 91;
    params.grow_start = 0;
    params.grow_end = 80;
    params.fade_start = 180;
    params.end = 220;
    params.size = 80.0F;
}

static void step(int count)
{
    while (count-- > 0) {
        draws = 0;
        STEP_CHILD(0);
    }
}

/* ---- its ball ----------------------------------------------------------- */

TEST(the_ball_grows_swells_and_fades)
{
    begin();
    e101_mk2_blast_create(&params);
    CHECK_FLOAT(children[0].collision.radius, 120.0F);
    step(1);
    CHECK_FLOAT(RECORD->size, 1.0F);
    CHECK_FLOAT(children[0].shapes[0].radius, 1.0F);
    step(78);
    CHECK_FLOAT(RECORD->size, 79.0F);
    step(1);
    CHECK_FLOAT(RECORD->size, 80.0F);
    step(1);
    CHECK_NEAR(RECORD->size, 80.95F, 1e-3F);
    CHECK_FLOAT(children[0].shapes[0].radius, 79.0F); /* it stays there */
    step(99);
    CHECK_NEAR(RECORD->size, 98.887F, 1e-2F);
    CHECK_FLOAT(gray, 0.4F);
    step(1);
    CHECK_NEAR(RECORD->size, 98.4F, 2e-2F);
    CHECK_NEAR(gray, 0.39F, 1e-4F);
    step(38);
    CHECK_NEAR(gray, 0.01F, 1e-4F);
    CHECK_INT(killed, 0);
    step(1);
    CHECK_INT(killed, 1);
    CHECK_INT(draws, 0);
}

TEST(its_growth_may_start_late)
{
    begin();
    params.grow_start = 40;
    e101_mk2_blast_create(&params);
    step(39);
    CHECK_FLOAT(RECORD->size, 0.0F);
    CHECK_INT(scatters, 0);
    step(1);
    CHECK_FLOAT(RECORD->size, 2.0F);
    CHECK_INT(scatters, 1);
}

TEST(it_hurts_until_it_fades_or_touches)
{
    begin();
    e101_mk2_blast_create(&params);
    step(180);
    CHECK_INT(registered, 180);
    CHECK_AT(CHILD(0)->pos, 10.0F, 20.0F, 30.0F);
    step(5);
    CHECK_INT(registered, 180);
    begin();
    e101_mk2_blast_create(&params);
    children[0].collision.flags |= COLLISION_HIT;
    children[0].collision.hit = &toucher;
    toucher.kind = COLLISION_ENEMY;
    step(5);
    CHECK_INT(registered, 5);
    toucher.kind = COLLISION_PLAYER;
    step(5);
    CHECK_INT(registered, 5);
    CHECK_FLOAT(RECORD->size, 10.0F); /* it still grows */
    begin();
    params.flags = BLAST_COPY_POS;
    e101_mk2_blast_create(&params);
    step(5);
    CHECK_INT(registered, 0);
}

TEST(it_keeps_its_place_or_follows)
{
    begin();
    e101_mk2_blast_create(&params);
    center.x = 99.0F;
    step(1);
    CHECK_AT(CHILD(0)->pos, 10.0F, 20.0F, 30.0F);
    begin();
    params.flags = BLAST_HURTS;
    e101_mk2_blast_create(&params);
    center.x = 99.0F;
    step(1);
    CHECK_AT(CHILD(0)->pos, 99.0F, 20.0F, 30.0F);
}

/* ---- its beams and puffs ------------------------------------------------ */

TEST(beams_swell_and_shrink)
{
    begin();
    e101_mk2_blast_create(&params);
    step(1);
    CHECK_AT(beam_at, 10.0F, 20.0F, 30.0F);
    CHECK_NEAR(beam_length, 1.745F, 1e-2F);
    step(89);
    CHECK_NEAR(beam_length, 100.0F, 1e-2F);
    step(89);
    CHECK_INT(beams, 179);
    CHECK_NEAR(beam_length, 1.82F, 0.1F);
    step(10);
    CHECK_INT(beams, 179);
    CHECK_INT(puffs, 44);
    CHECK_INT(scatters, 45);
}

TEST(beams_wait_for_their_start)
{
    begin();
    params.beam_start = 90;
    e101_mk2_blast_create(&params);
    step(90);
    CHECK_INT(beams, 0);
    step(1);
    CHECK_INT(beams, 1);
}

TEST(it_lasts_as_long_as_its_beams)
{
    begin();
    params.beam_end = 300;
    e101_mk2_blast_create(&params);
    step(299);
    CHECK_INT(killed, 0);
    step(1);
    CHECK_INT(killed, 1);
}

TEST(puffs_burst_about_its_middle)
{
    begin();
    params.grow_start = 1000;
    params.fade_start = 1000;
    params.end = 2000;
    params.grow_end = 1100;
    e101_mk2_blast_create(&params);
    step(88);
    roll_all(0.0F);
    step(4); /* the sine is all but 1 here */
    CHECK_NEAR(puff_scale, 1.1F * 0.45F, 1e-3F);
    CHECK_AT(puff_at, -0.75F, 9.25F, 19.25F);
    roll_all(0.5F);
    step(4);
    CHECK_AT(puff_at, 10.0F, 20.0F, 30.0F);
    CHECK_INT(puffs, 24);
}

TEST(puffs_burst_on_the_ball)
{
    static const struct {
        Float x, y; /* the rolls of the two turns */
        NJS_POINT3 at;
    } cases[] = {{0.0F, 0.0F, {0.0F, 0.0F, 4.0F}},
                 {0.0F, 0.25F, {4.0F, 0.0F, 0.0F}},
                 {0.25F, 0.0F, {0.0F, -4.0F, 0.0F}},
                 {0.5F, 0.0F, {0.0F, 0.0F, -4.0F}}};
    int i;

    for (i = 0; i < 4; i++) {
        int next = 0;

        begin();
        params.beam_start = 100;
        e101_mk2_blast_create(&params);
        /* a turn asks twice unless its first roll is 0 */
        if (cases[i].x != 0.0F) {
            rolls[next++] = cases[i].x;
        }
        rolls[next++] = cases[i].x;
        while (next < ROLLS) {
            rolls[next++] = cases[i].y;
        }
        roll = 0;
        step(4);
        CHECK_INT(scatters, 1);
        CHECK_AT(puff_at, 10.0F + cases[i].at.x, 20.0F + cases[i].at.y,
                 30.0F + cases[i].at.z);
    }
}

/* ---- its drawing -------------------------------------------------------- */

TEST(it_is_drawn_with_its_mirror)
{
    begin();
    e101_mk2_blast_create(&params);
    RECORD->size = 125.0F;
    step(1);
    CHECK_INT(draws, 2);
    CHECK_AT(draw_at[0], 10.0F, 20.0F, 30.0F);
    CHECK_AT(draw_up[0], 12.0F, 22.0F, 30.0F);
    CHECK_AT(draw_at[1], 10.0F, 20.0F, 30.0F);
    CHECK_AT(draw_up[1], 12.0F, 18.0F, 30.0F);
    CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
    frame_step = 1;
    step(1);
    CHECK_INT(draws, 0);
}

TEST(it_turns_through_seven_textures)
{
    int i;

    begin();
    e101_mk2_blast_create(&params);
    for (i = 1; i <= 60; i++) {
        step(1);
        CHECK_INT((int)ball_paint.attr_texId, (i / 4) % 7);
    }
}

TEST(without_room_there_is_none)
{
    begin();
    no_memory = TRUE;
    e101_mk2_blast_create(&params);
    CHECK_INT(destroyed, 1);
    no_tasks = TRUE;
    e101_mk2_blast_create(&params);
    CHECK_INT(destroyed, 1);
}
