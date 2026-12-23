/* modules/b_robo/blast.c: a blast with a ball that hurts, which nothing in
 * the game makes: its beams, its sphere, its fade */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_robo/blast.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"

#include "modules/b_chaos0/children.h"

#define TASK (&children[0].task)
#define BLAST (&room.blast)
#define SPHERE (&children[0].shapes[0])

static union {
    void *pointer;
    Uint8 bytes[0x13000];
} models;
Uint8 *erobo_models = models.bytes;
NJS_TEXLIST *erobo_textures;
static NJS_MODEL ball_model;
static NJS_MATERIAL ball_paint;
static union {
    void *pointer;
    struct blast blast;
} room;
static NJS_MATRIX stack[16];
static NJS_POINT3 middle, top;
static struct blast_params params;
static struct collision_work toucher;
static Bool no_room;
static int destroyed, beams, balls;
static Float beam_length, tint;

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
    CHECK_INT(beam->max_speed, 0x77);
    beam_length = beam->length;
    beams++;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    (void)list;
    return 0;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(alpha, 1.0F);
    CHECK_FLOAT(red, green);
    CHECK_FLOAT(red, blue);
    tint = red;
}

void njDrawObject(NJS_OBJECT *object)
{
    NJS_POINT3 one = {0.0F, 1.0F, 0.0F};

    CHECK_PTR(object, models.bytes + BALL_OBJECT);
    njCalcPoint(NULL, &one, &top);
    CHECK_INT(top.y > middle.y || BLAST->size == 0.0F,
              balls % 2 == 0 || BLAST->size == 0.0F);
    balls++;
}

static void begin(int flags)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&toucher, 0, sizeof toucher);
    ball_model.mats = &ball_paint;
    ((NJS_OBJECT *)(models.bytes + BALL_OBJECT))->model = &ball_model;
    no_room = FALSE;
    destroyed = beams = balls = 0;
    frame_step = 0;
    middle.x = 1.0F;
    middle.y = 2.0F;
    params.pos = &middle;
    params.flags = flags;
    params.beam_start = 4;
    params.beam_end = 20;
    params.beam_length = 100.0F;
    params.beam_speed = 0x77;
    params.grow_start = 10;
    params.grow_end = 20;
    params.fade_start = 30;
    params.end = 40;
    params.size = 63.0F;
    erobo_blast_create(&params);
}

static void step(int count)
{
    while (count-- > 0) {
        TASK->step(TASK);
    }
}

TEST(it_ends_with_the_later_of_beams_and_ball)
{
    begin(0);
    CHECK_FLOAT(children[0].collision.radius, 103.0F);
    step(39);
    CHECK_INT(killed, 0);
    CHECK_INT(balls, 78);
    CHECK_INT(registered, 0); /* it hurts nobody unless asked */
    step(1);
    CHECK_INT(killed, 1);
    begin(0);
    BLAST->params.beam_end = 50;
    step(49);
    CHECK_INT(killed, 0);
    step(1);
    CHECK_INT(killed, 1);
}

TEST(its_beams_swing_out_and_back)
{
    begin(0);
    CHECK_INT(BLAST->beam_turn, 0x800);
    step(4);
    CHECK_INT(beams, 0);
    step(1);
    CHECK_INT(beams, 1);
    CHECK_NEAR(beam_length, 19.51F, 1e-2F);
    step(7);
    CHECK_NEAR(beam_length, 100.0F, 1e-2F);
    step(20);
    CHECK_INT(beams, 15);
    BLAST->beam_phase = 0x8000;
    blast_beams(TASK); /* a swing below 0 makes none */
    CHECK_INT(beams, 15);
}

TEST(its_sphere_grows_with_the_ball_to_its_size)
{
    begin(BLAST_HURTS);
    step(9);
    CHECK_FLOAT(SPHERE->radius, 0.0F);
    CHECK_INT(registered, 9);
    step(1);
    CHECK_NEAR(SPHERE->radius, 6.3F, 1e-4F);
    step(9);
    CHECK_NEAR(SPHERE->radius, 63.0F, 1e-3F);
    step(1);
    CHECK_NEAR(BLAST->size, 69.3F, 1e-3F); /* the ball swells on */
    CHECK_NEAR(SPHERE->radius, 63.0F, 1e-3F);
    step(1);
    CHECK_NEAR(BLAST->size, 75.285F, 1e-3F);
    step(9);
    CHECK_INT(registered, 30);
    step(1); /* and stops hurting as it fades */
    CHECK_INT(registered, 30);
}

TEST(it_stops_hurting_once_it_meets_a_player)
{
    static const struct {
        int kind, flags;
        Bool hurts;
    } cases[] = {{COLLISION_PLAYER, COLLISION_HIT, FALSE},
                 {COLLISION_ENEMY, COLLISION_HIT, TRUE},
                 {COLLISION_PLAYER, 0, TRUE}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(BLAST_HURTS);
        step(12);
        toucher.kind = (Uint16)cases[i].kind;
        children[0].collision.hit = &toucher;
        children[0].collision.flags = cases[i].flags;
        step(1);
        CHECK_INT(registered, 12 + cases[i].hurts);
    }
}

TEST(it_keeps_its_place_or_follows_another)
{
    int copies;

    for (copies = 0; copies < 2; copies++) {
        begin(BLAST_HURTS | (copies ? BLAST_COPY_POS : 0));
        middle.x = 50.0F;
        step(1);
        CHECK_FLOAT(CHILD(0)->pos.x, copies ? 1.0F : 50.0F);
    }
}

TEST(it_fades_and_changes_texture)
{
    begin(0);
    step(9);
    CHECK_INT((int)ball_paint.attr_texId, 0);
    step(3);
    CHECK_INT((int)ball_paint.attr_texId, 3);
    step(12);
    CHECK_INT((int)ball_paint.attr_texId, 6);
    step(4);
    CHECK_INT((int)ball_paint.attr_texId, 0);
    step(2);
    CHECK_FLOAT(tint, 0.4F);
    step(5);
    CHECK_NEAR(tint, 0.2F, 1e-5F);
    frame_step = 1;
    step(1);
    CHECK_INT(balls, 70);
    CHECK_FLOAT(tint, 0.2F);
}

TEST(without_room_there_is_none)
{
    begin(0);
    no_room = TRUE;
    children_begin();
    erobo_blast_create(&params);
    CHECK_INT(destroyed, 1);
    no_tasks = TRUE;
    erobo_blast_create(&params);
    CHECK_INT(destroyed, 1);
}
