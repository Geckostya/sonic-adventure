/* modules/b_e101_r/defeat_blast.c: a blast nothing in the game makes: its
 * beams and puffs, its column and pieces, and its end */
#include "check.h"

#include <ninja.h>

#include "b_e101_r/defeat_blast.c"

#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define RECORD ((struct defeat_blast *)children[0].task.extra)

static NJS_MATRIX stack[16];
static _Alignas(16) Uint8 models[0xe000];
static NJS_POINT3 center, puff_at, drawn_at[32], drawn_up[32], drawn_x[32];
static Sint32 drawn_object[32];
static struct blast_params params;
static Float beam_length, puff_scale, alpha, told_size;
static int beams, puffs, draws, destroyed, mode, told;

void task_destroy(struct task *task)
{
    CHECK(task != NULL);
    destroyed++;
}

void e101_r_camera_set_mode(int to)
{
    mode = to;
}

void e101_r_camera_set_blast_size(Float size)
{
    told_size = size;
    told++;
}

void beam_create(NJS_POINT3 *pos, struct beam_params *beam)
{
    CHECK_PTR(pos, &center);
    CHECK_INT(beam->max_speed, 77);
    beam_length = beam->length;
    beams++;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    puff_at = *pos;
    puff_scale = scale;
    puffs++;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    CHECK_FLOAT(r + g + b, 3.0F);
    alpha = a;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK(draws < 32);
    drawn_object[draws] = (Sint32)((Uint8 *)object - models);
    drawn_at[draws] = placed(0.0F, 0.0F, 0.0F);
    drawn_up[draws] = placed(0.0F, 1.0F, 0.0F);
    drawn_x[draws++] = placed(1.0F, 0.0F, 0.0F);
}

static void begin(void)
{
    children_begin();
    roll_all(0.25F);
    njInitMatrix(stack, 16, 0);
    e101_r_models = models;
    beams = puffs = draws = destroyed = told = 0;
    mode = -1;
    center.x = 10.0F;
    center.y = 20.0F;
    center.z = 30.0F;
    memset(&params, 0, sizeof params);
    params.pos = &center;
    params.beam_start = 10;
    params.beam_end = 100;
    params.beam_length = 50.0F;
    params.beam_speed = 77;
    params.end = 120;
    e101_mk2_defeat_blast_create(&params);
}

static void step(int count)
{
    while (count-- > 0) {
        draws = 0;
        STEP_CHILD(0);
    }
}

TEST(beams_and_puffs_swell_between_two_steps)
{
    begin();
    step(10);
    CHECK_INT(beams, 0);
    step(1);
    CHECK_INT(beams, 1);
    CHECK_NEAR(beam_length, 50.0F * sinf(0.0349F), 1e-2F);
    step(44);
    CHECK_NEAR(beam_length, 50.0F, 1e-2F);
    roll_all(0.0F);
    step(1);
    CHECK_NEAR(puff_scale, 1.1F * 0.6F, 1e-3F);
    CHECK_NEAR(puff_at.x, 10.0F - (43.5F * 0.5F), 0.05F);
    CHECK_NEAR(puff_at.y, 20.0F - (43.5F * 0.5F), 0.05F);
    CHECK_NEAR(puff_at.z, 30.0F - (43.5F * 0.5F), 0.05F);
    step(50);
    CHECK_INT(beams, 89);
    CHECK_INT(puffs, 44);
}

TEST(it_ends_by_slowing_the_camera)
{
    begin();
    step(119);
    CHECK_INT(told, 119);
    CHECK_FLOAT(told_size, 0.0F); /* nothing grows its ball */
    CHECK_INT(mode, -1);
    CHECK_INT(killed, 0);
    step(1);
    CHECK_INT(mode, E101_R_CAMERA_ORBIT_END);
    CHECK_INT(killed, 1);
    CHECK_INT(told, 119);
    CHECK_INT(draws, 0);
}

TEST(it_draws_a_ball_a_column_and_pieces_twice)
{
    int i;

    begin();
    RECORD->size = 63.0F;
    RECORD->piece_stretch = 3.0F;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 22);
    CHECK_FLOAT(alpha, 0.8F);
    CHECK_INT(drawn_object[0], 0xaacc);
    CHECK_AT(drawn_up[0], 10.0F, 21.0F, 30.0F);
    CHECK_INT(drawn_object[1], 0xaacc);
    CHECK_AT(drawn_up[1], 10.0F, 19.0F, 30.0F);
    CHECK_INT(drawn_object[2], 0xdefc);
    CHECK_AT(drawn_up[2], 10.0F, 22.0F, 30.0F); /* stretched to twice */
    CHECK_INT(drawn_object[12], 0xdefc);
    CHECK_AT(drawn_up[12], 10.0F, 18.0F, 30.0F);
    for (i = 0; i < 9; i++) {
        Float height = defeat_pieces[i].height;

        CHECK_INT(drawn_object[3 + i], defeat_pieces[i].object);
        CHECK_AT(drawn_at[3 + i], 10.0F, 20.0F + height, 30.0F);
        CHECK_AT(drawn_up[3 + i], 10.0F, 23.0F + height, 30.0F);
        CHECK_AT(drawn_x[3 + i], 10.0F, 20.0F + height, 29.0F);
        CHECK_INT(drawn_object[13 + i], defeat_pieces[i].object);
        CHECK_AT(drawn_at[13 + i], 10.0F, 20.0F - height, 30.0F);
        CHECK_AT(drawn_up[13 + i], 10.0F, 17.0F - height, 30.0F);
        CHECK_AT(drawn_x[13 + i], 10.0F, 20.0F - height, 31.0F);
    }
    CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
}

TEST(a_puff_scatters_onto_a_ball)
{
    begin();
    roll_all(0.0F);
    e101_mk2_defeat_blast_scatter(&center, 5.0F, 0.7F);
    CHECK_AT(puff_at, 10.0F, 20.0F, 35.0F);
    CHECK_FLOAT(puff_scale, 0.7F);
    roll_all(0.25F); /* a quarter about y, which x's leaves as it is */
    e101_mk2_defeat_blast_scatter(&center, 5.0F, 0.7F);
    CHECK_AT(puff_at, 15.0F, 20.0F, 30.0F);
}

TEST(without_room_there_is_none)
{
    begin();
    no_memory = TRUE;
    e101_mk2_defeat_blast_create(&params);
    CHECK_INT(destroyed, 1);
    no_tasks = TRUE;
    e101_mk2_defeat_blast_create(&params);
    CHECK_INT(destroyed, 1);
}
