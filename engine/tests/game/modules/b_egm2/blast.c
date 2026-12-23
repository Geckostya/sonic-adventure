/* modules/b_egm2/blast.c: the street's blasts: their beams and puffs, the
 * ball that swells and fades, and the sphere that hurts */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <string.h>

#include "b_egm2/blast.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#define TASK (&children[0].task)
#define BLAST (&room.blast)
#define SPHERE (&children[0].shapes[0])

static union {
    void *pointer;
    struct blast blast;
} room;
static NJS_MATRIX stack[16];
static NJS_MODEL ball_model;
static NJS_MATERIAL ball_paint;
static NJS_POINT3 middle;
static struct blast_params params;
static Bool no_room;
static int destroyed, beams, puffs, balls;
static Float beam_length, tint, puff_scale, half_height;
static NJS_POINT3 puff_at, drawn_at;

void *heap_alloc(int size)
{
    CHECK_INT(size, (int)sizeof room.blast);
    memset(&room, 0xcd, sizeof room);
    return no_room ? NULL : &room;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, TASK);
    destroyed++;
}

void beam_create(NJS_POINT3 *pos, struct beam_params *beam)
{
    CHECK_PTR(pos, BLAST->params.pos);
    CHECK_INT(beam->max_speed, 0x99);
    beam_length = beam->length;
    beams++;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    puff_at = *pos;
    puff_scale = scale;
    puffs++;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &egm2_baku_texlist);
    return 0;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(alpha, 0.0F);
    CHECK_FLOAT(red, green);
    CHECK_FLOAT(red, blue);
    tint = red;
}

void njDrawObject(NJS_OBJECT *object)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F}, one = {0.0F, 63.0F, 0.0F}, top;

    CHECK_PTR(object, blast_ball_object);
    njCalcPoint(NULL, &origin, &drawn_at);
    njCalcPoint(NULL, &one, &top);
    if (balls++ % 2 == 0) {
        half_height = top.y - drawn_at.y;
    } else { /* the same dome upside down */
        CHECK_NEAR(drawn_at.y - top.y, half_height, 1e-3F);
    }
}

/* a blast of beams 4 to 20, whose ball grows from 10 to 20 */
static void begin(int flags)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    ball_model.mats = &ball_paint;
    blast_ball_object->model = &ball_model;
    no_room = FALSE;
    destroyed = beams = puffs = balls = 0;
    frame_step = 0;
    roll_all(0.5F);
    middle.x = 1.0F;
    middle.y = 2.0F;
    middle.z = 3.0F;
    params.pos = &middle;
    params.flags = flags;
    params.beam_start = 4;
    params.beam_end = 20;
    params.beam_length = 100.0F;
    params.beam_speed = 0x99;
    params.grow_start = 10;
    params.grow_end = 20;
    params.fade_start = 30;
    params.end = 40;
    params.size = 50.0F;
    egg_walker_blast_create(&params);
}

static void step(int count)
{
    while (count-- > 0) {
        TASK->step(TASK);
    }
}

TEST(it_ends_with_the_later_of_beams_and_ball)
{
    static const struct {
        int beam_end, end, lasts;
    } cases[] = {{20, 40, 40}, {50, 40, 50}, {40, 40, 40}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(0);
        BLAST->params.beam_end = cases[i].beam_end;
        BLAST->params.end = cases[i].end;
        step(cases[i].lasts - 1);
        CHECK_INT(killed, 0);
        CHECK_INT(balls, 2 * (cases[i].lasts - 1));
        CHECK_INT(registered, 0);
        step(1);
        CHECK_INT(killed, 1);
        CHECK_INT(balls, 2 * cases[i].lasts); /* its last step draws too */
    }
}

TEST(beams_that_end_as_they_start_make_none)
{
    begin(0);
    params.beam_start = params.beam_end = 0;
    children_begin();
    egg_walker_blast_create(&params);
    CHECK_INT(BLAST->beam_turn, 0);
    step(39);
    CHECK_INT(beams, 0);
    CHECK_INT(puffs, 0);
    CHECK_INT(killed, 0);
}

TEST(its_beams_and_puffs_swell_and_die_back)
{
    begin(0);
    CHECK_INT(BLAST->beam_turn, 0x800);
    step(4);
    CHECK_INT(beams, 0);
    CHECK_INT(puffs, 0);
    step(1);
    CHECK_INT(beams, 1);
    CHECK_NEAR(beam_length, 19.51F, 1e-2F);
    step(3);
    CHECK_INT(puffs, 1);
    CHECK_NEAR(puff_scale, 0.45F * 0.8071F, 1e-3F);
    CHECK_NEAR(puff_at.x, 1.0F, 1e-3F);
    roll_all(0.0F);
    step(4);
    CHECK_NEAR(beam_length, 100.0F, 1e-2F);
    CHECK_INT(puffs, 2);
    CHECK_NEAR(puff_scale, 0.495F, 1e-3F);
    CHECK_NEAR(puff_at.x, 1.0F - 10.75F, 1e-3F); /* half a cube of 21.5 */
    CHECK_NEAR(puff_at.y, 2.0F - 10.75F, 1e-3F);
    CHECK_NEAR(puff_at.z, 3.0F - 10.75F, 1e-3F);
    step(20);
    CHECK_INT(beams, 15);
    CHECK_INT(puffs, 3);
    BLAST->beam_phase = 0x8000;
    blast_beams(TASK); /* a swing below 0 makes none */
    CHECK_INT(beams, 15);
}

TEST(its_ball_grows_and_swells_on_ever_slower)
{
    begin(BLAST_HURTS);
    step(9);
    CHECK_FLOAT(BLAST->size, 0.0F);
    CHECK_FLOAT(SPHERE->radius, 0.0F);
    step(1);
    CHECK_NEAR(BLAST->size, 5.0F, 1e-4F);
    CHECK_NEAR(half_height, 5.0F, 1e-3F);
    step(9);
    CHECK_NEAR(SPHERE->radius, 50.0F, 1e-3F);
    step(1);
    CHECK_NEAR(BLAST->size, 55.0F, 1e-3F);
    CHECK_NEAR(SPHERE->radius, 50.0F, 1e-3F); /* the sphere stays */
    step(1);
    CHECK_NEAR(BLAST->size, 59.75F, 1e-3F);
    step(1);
    CHECK_NEAR(BLAST->size, 59.75F + (5.0F * 0.9025F), 1e-3F);
}

TEST(it_hurts_to_its_very_end_if_asked)
{
    begin(BLAST_HURTS);
    step(40);
    CHECK_INT(registered, 40);
    CHECK_INT(killed, 1);
    CHECK_INT(children[0].collision.kind, COLLISION_ENEMY);
}

TEST(it_keeps_its_place_or_follows_another)
{
    int copies;

    for (copies = 0; copies < 2; copies++) {
        begin(BLAST_HURTS | (copies ? BLAST_COPY_POS : 0));
        middle.x = 50.0F;
        step(1);
        CHECK_FLOAT(CHILD(0)->pos.x, copies ? 1.0F : 50.0F);
        CHECK_FLOAT(CHILD(0)->pos.z, 3.0F);
        CHECK_FLOAT(drawn_at.x, copies ? 1.0F : 50.0F);
    }
}

TEST(it_fades_and_changes_texture)
{
    Float size;

    begin(0);
    ball_paint.attr_texId = 99;
    step(9);
    CHECK_INT((int)ball_paint.attr_texId, 99); /* none before it grows */
    step(1);
    CHECK_INT((int)ball_paint.attr_texId, 5);
    step(5);
    CHECK_INT((int)ball_paint.attr_texId, 7);
    step(1);
    CHECK_INT((int)ball_paint.attr_texId, 0);
    step(14);
    CHECK_FLOAT(tint, 1.0F);
    size = BLAST->size + BLAST->growth;
    step(1);
    CHECK_NEAR(tint, 0.9F, 1e-5F);
    CHECK_NEAR(BLAST->size, size * 0.995F, 1e-3F);
    step(4);
    CHECK_NEAR(tint, 0.5F, 1e-5F);
    frame_step = 1;
    step(1);
    CHECK_INT(balls, 70);
    CHECK_NEAR(BLAST->alpha, 0.4F, 1e-5F);
    frame_step = 0;
    step(4);
    CHECK_NEAR(tint, 0.0F, 1e-5F);
}

TEST(without_room_there_is_none)
{
    begin(0);
    no_room = TRUE;
    children_begin();
    egg_walker_blast_create(&params);
    CHECK_INT(destroyed, 1);
    CHECK_PTR(TASK->extra, NULL);
    no_tasks = TRUE;
    egg_walker_blast_create(&params);
    CHECK_INT(destroyed, 1);
}
