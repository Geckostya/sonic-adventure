/* modules/b_robo/explosion.c: ZERO's last explosion: its beams, its puffs,
 * its ball that grows and fades, and the camera it drives */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <string.h>

#include "b_robo/explosion.c"

#include "system/frame.h"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#define TASK (&children[0].task)
#define BLAST (&room.explosion)

static union {
    void *pointer;
    Uint8 bytes[0x17000];
} models;
Uint8 *erobo_models = models.bytes;
NJS_TEXLIST *erobo_textures;
static union {
    void *pointer;
    struct explosion explosion;
} room;
static NJS_MATRIX stack[16];
static NJS_POINT3 middle;
static struct blast_params params;
static Bool no_room;
static int destroyed, beams, puffs, crackles, outs, trees;
static NJS_POINT3 puff_at;
static Float puff_scale, beam_length, reach, alpha;
static struct tree {
    int object;
    NJS_POINT3 at, top;
} drawn[2 * (RINGS + 2)];

/* ---- the fakes ---------------------------------------------------------- */

void *heap_alloc(int size)
{
    CHECK_INT(size, (int)sizeof room.explosion);
    memset(&room, 0xcd, sizeof room);
    return no_room ? NULL : &room;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, TASK);
    destroyed++;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)id;
    (void)priority;
    (void)y;
    (void)z;
    CHECK_INT(se, SE_CRACKLE);
    CHECK_INT(volume, -16);
    CHECK_FLOAT(x, middle.x);
    crackles++;
    return 0;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    puff_at = *pos;
    puff_scale = scale;
    puffs++;
}

void erobo_beams_create(NJS_POINT3 *pos, Float length, Angle speed)
{
    CHECK_PTR(pos, &middle);
    CHECK_INT(speed, 0x5b);
    beam_length = length;
    beams++;
}

void erobo_camera_set_reach(Float to)
{
    reach = to;
}

void erobo_camera_set_mode(enum erobo_camera_mode mode)
{
    CHECK_INT(mode, EROBO_CAMERA_CIRCLE_OUT);
    outs++;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    (void)list;
    return 0;
}

void draw_set_material(Float to, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red + green + blue, 3.0F);
    alpha = to;
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F}, one = {0.0F, 1.0F, 0.0F};
    struct tree *tree = &drawn[trees++ % (2 * (RINGS + 2))];

    tree->object = (int)((Uint8 *)object - models.bytes);
    njCalcPoint(NULL, &origin, &tree->at);
    njCalcPoint(NULL, &one, &tree->top);
}

/* ---- the setting -------------------------------------------------------- */

/* the explosion erobo_explosion_start asks for */
static void begin(void)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    no_room = FALSE;
    destroyed = beams = puffs = crackles = outs = trees = 0;
    middle.x = 10.0F;
    middle.y = 20.0F;
    middle.z = 30.0F;
    params.pos = &middle;
    params.flags = 0;
    params.beam_start = 0;
    params.beam_end = 300;
    params.beam_length = 130.0F;
    params.beam_speed = 0x5b;
    params.grow_start = 200;
    params.grow_end = 250;
    params.fade_start = 300;
    params.end = 330;
    params.size = 30.0F;
    roll_all(0.5F);
    erobo_explosion_create(&params);
}

static void step(int count)
{
    while (count-- > 0) {
        TASK->step(TASK);
    }
}

TEST(it_lasts_as_long_as_its_ball_and_its_beams)
{
    static const struct {
        int beam_end, end, lasts;
    } cases[] = {{300, 330, 330}, {340, 330, 340}};
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        BLAST->params.beam_end = cases[i].beam_end;
        step(cases[i].lasts - 1);
        CHECK_INT(killed, 0);
        CHECK_INT(trees, 22 * (cases[i].lasts - 1));
        CHECK_INT(beams, cases[i].beam_end - 1);
        step(1);
        CHECK_INT(killed, 1);
    }
}

TEST(without_room_there_is_none)
{
    begin();
    no_room = TRUE;
    children_begin();
    erobo_explosion_create(&params);
    CHECK_INT(destroyed, 1);
    no_tasks = TRUE;
    erobo_explosion_create(&params);
    CHECK_INT(destroyed, 1);
}

TEST(its_beams_swell_and_die_back)
{
    begin();
    CHECK_INT(BLAST->beam_turn, 109);
    step(1);
    CHECK_NEAR(beam_length, 1.359F, 1e-2F);
    step(149);
    CHECK_NEAR(beam_length, 130.0F, 0.1F);
    step(149);
    CHECK_NEAR(beam_length, 2.0F, 1.0F);
    CHECK_INT(beams, 299);
    step(1);
    CHECK_INT(beams, 299);
}

TEST(a_puff_comes_every_seventh_step_and_half_crackle)
{
    begin();
    step(6);
    CHECK_INT(puffs, 0);
    step(1);
    CHECK_INT(puffs, 1);
    CHECK_INT(crackles, 1); /* a half is just enough */
    CHECK_NEAR(puff_at.x, 10.0F, 1e-3F);
    CHECK_NEAR(puff_at.y, 20.0F, 1e-3F);
    CHECK_NEAR(puff_scale, 0.6F * (0.0731F + 0.1F), 1e-3F);
    roll_all(0.51F);
    step(7);
    CHECK_INT(puffs, 2);
    CHECK_INT(crackles, 1);
    roll_all(0.0F);
    step(136); /* to step 150 */
    CHECK_INT(puffs, 21);
    CHECK_NEAR(puff_at.x, 10.0F - 21.7F, 0.2F); /* half a cube of 43.4 */
    CHECK_NEAR(puff_at.z, 30.0F - 21.7F, 0.2F);
}

TEST(its_ball_grows_with_a_boom)
{
    begin();
    step(199);
    CHECK_LOG("");
    CHECK_FLOAT(BLAST->size, 0.0F);
    CHECK_FLOAT(BLAST->column_scale, 2.0F);
    step(1);
    CHECK_LOG("sound 300;");
    CHECK_NEAR(BLAST->size, 0.6F, 1e-5F);
    CHECK_NEAR(reach, 0.6F, 1e-5F);
    CHECK_NEAR(BLAST->ring_scale, 0.99F, 1e-5F);
    CHECK_NEAR(BLAST->column_scale, 1.94F, 1e-5F);
    step(49);
    CHECK_LOG("");
    CHECK_NEAR(BLAST->size, 30.0F, 1e-3F);
    step(1);
    CHECK_NEAR(BLAST->size, 30.6F, 1e-3F);
    step(1);
    CHECK_NEAR(BLAST->size, 31.17F, 1e-3F);
    step(49);
    CHECK_NEAR(BLAST->size, 41.08F, 0.1F); /* 12 more at the most */
    CHECK_INT(outs, 1);
}

TEST(it_fades_out_as_it_swells)
{
    Float size;

    begin();
    step(300);
    CHECK_FLOAT(BLAST->alpha, 0.8F);
    size = BLAST->size;
    step(1);
    CHECK_NEAR(BLAST->alpha, 0.8F * 29.0F / 30.0F, 1e-4F);
    CHECK_NEAR(BLAST->size / size, 1.005F, 2e-3F);
    step(14);
    CHECK_NEAR(alpha, 0.4F, 1e-4F);
    step(14);
    CHECK_NEAR(alpha, 0.0267F, 1e-3F);
    CHECK_INT(outs, 30);
}

TEST(puffs_come_on_its_shell_every_third_step)
{
    static const Float turns[] = {0.0F, 0.13F, 0.5F, 0.77F};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        roll_all(turns[i]);
        explosion_shell_puff(&middle, 12.0F, 0.5F);
        CHECK_NEAR(njDistanceP2P(&puff_at, &middle), 12.0F, 1e-3F);
        CHECK_FLOAT(puff_scale, 0.5F);
        if (i == 0) {
            CHECK_NEAR(puff_at.z, 42.0F, 1e-3F);
        }
    }
    begin();
    BLAST->params.beam_start = 1000; /* no beams, so no other puffs */
    step(200);
    CHECK_INT(puffs, 0);
    step(1);
    CHECK_INT(puffs, 1);
    step(99);
    CHECK_INT(puffs, 34);
    step(29);
    CHECK_INT(puffs, 34); /* none as it fades */
}

TEST(its_rings_turn_by_turns)
{
    int i;

    begin();
    for (i = 0; i < RINGS; i++) {
        CHECK_INT(BLAST->rings[i].ang, 0x8000);
    }
    step(210);
    for (i = 0; i < RINGS; i++) {
        CHECK_INT(BLAST->rings[i].ang,
                  0x8000 + ((i % 2 == 0 ? 11 : -11) * NJM_DEG_ANG(1)));
    }
}

TEST(it_is_drawn_with_its_mirror_image)
{
    int i;

    begin();
    BLAST->size = 63.0F;
    BLAST->ring_scale = 0.5F;
    BLAST->column_scale = 0.25F;
    frame_step = 1; /* on every step */
    explosion_draw(TASK);
    CHECK_INT(trees, 22);
    CHECK_INT(drawn[0].object, SHELL_OBJECT);
    CHECK_INT(drawn[1].object, SHELL_OBJECT);
    CHECK_NEAR(drawn[0].top.y, 21.0F, 1e-4F);
    CHECK_NEAR(drawn[1].top.y, 19.0F, 1e-4F);
    CHECK_INT(drawn[2].object, COLUMN_OBJECT);
    CHECK_NEAR(drawn[2].top.y, 20.25F, 1e-4F);
    CHECK_INT(drawn[12].object, COLUMN_OBJECT);
    CHECK_NEAR(drawn[12].top.y, 19.75F, 1e-4F);
    for (i = 0; i < RINGS; i++) {
        CHECK_INT(drawn[3 + i].object, (int)ring_models[i].object);
        CHECK_NEAR(drawn[3 + i].at.y, 20.0F + ring_models[i].height, 1e-3F);
        CHECK_NEAR(drawn[13 + i].at.y, 20.0F - ring_models[i].height, 1e-3F);
        CHECK_NEAR(drawn[3 + i].top.y - drawn[3 + i].at.y, 0.5F, 1e-3F);
        CHECK_FLOAT(drawn[3 + i].at.x, 10.0F);
    }
}
