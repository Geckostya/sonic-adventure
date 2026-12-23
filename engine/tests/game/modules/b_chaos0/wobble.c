/* modules/b_chaos0/wobble.c: how the node's points sway, and how it blinks */
#include "check.h"

#include <ninja.h>
#include <stdlib.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos0/wobble.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_MODEL model;
static NJS_MATERIAL paint;
static NJS_POINT3 rest[4];
static struct chaos chaos;
static void *blocks[2];
static int allocated, room, given_back, destroyed;
static NJS_ARGB *shown;

void *heap_alloc(int size)
{
    if (allocated == room) {
        return NULL;
    }
    CHECK_INT(size, allocated == 0 ? 4 * (int)sizeof(NJS_POINT3)
                                   : 42 * (int)sizeof(Angle));
    return blocks[allocated++] = malloc((size_t)size);
}

void heap_free(void *mem)
{
    CHECK(mem == blocks[0] || mem == blocks[1]);
    free(mem);
    given_back++;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    destroyed++;
}

void set_material(NJS_ARGB *mat)
{
    shown = mat;
}

/* of the model's four points, the first and the last wobble */
static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&model, 0, sizeof model);
    memset(&paint, 0, sizeof paint);
    rest[0].x = 0.0F;
    rest[0].y = 0.0F;
    rest[0].z = 5.0F;
    rest[1].x = 1.0F;
    rest[2].x = 2.0F;
    rest[3].x = 3.0F;
    rest[3].y = 4.0F;
    rest[3].z = 6.0F;
    model.points = rest;
    model.nbPoint = 4;
    model.mats = &paint;
    chaos0_wobble_node.model = &model;
    wobble_indices[0] = 0;
    wobble_indices[1] = 3;
    wobble_indices[2] = -1;
    chaos_record = &chaos;
    allocated = given_back = destroyed = 0;
    room = 2;
    task_create(TASK_WORK, 1, chaos0_wobble_step);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

#define MOTION (&children[0].motion)

TEST(still_points_stay_as_modelled)
{
    int i;

    begin();
    step(5);
    CHECK(model.points != rest);
    CHECK_PTR(chaos0_wobble_motion, MOTION);
    for (i = 0; i < 4; i++) {
        CHECK_AT(model.points[i], rest[i].x, rest[i].y, rest[i].z);
    }
    CHECK_INT(chaos0_wobble_radii[1], 5 * 1536);
    CHECK_INT(MOTION->phase, 0x1000);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(given_back, 2);
    CHECK_PTR(model.points, rest);
}

TEST(a_push_sways_the_far_points_most)
{
    Float ang, x, y;

    begin();
    step(1);
    chaos0_wobble_push(1.0F);
    CHECK_FLOAT(MOTION->speed.z, 0.6F);
    step(3);
    CHECK_NEAR(MOTION->speed.z, 0.6F * 0.98F * 0.98F * 0.98F, 1e-5F);
    /* the phase is a quarter turn, and the point is 5 out: 1 + 15 / 16 */
    CHECK_NEAR(CHILD(0)->ang.z, 1156.0F, 2.0F);
    ang = (Float)CHILD(0)->ang.z * 1.9375F * 3.14159265F / 32768.0F;
    x = (3.0F * cosf(ang)) - (4.0F * sinf(ang));
    y = (3.0F * sinf(ang)) + (4.0F * cosf(ang));
    CHECK_AT(model.points[3], x, y, 6.0F);
    CHECK_AT(model.points[0], 0.0F, 0.0F, 5.0F);
    CHECK_AT(model.points[1], 1.0F, 0.0F, 0.0F);
    CHECK_AT(rest[3], 3.0F, 4.0F, 6.0F);
}

TEST(pushes_have_a_limit_and_a_wobble_an_end)
{
    int count = 0;

    begin();
    step(1);
    chaos0_wobble_push(50.0F);
    CHECK_FLOAT(MOTION->speed.z, 1.2F);
    chaos0_wobble_push(0.4F);
    CHECK_NEAR(MOTION->speed.z, 0.96F, 1e-5F);
    chaos0_wobble_push(-3.0F); /* which has no limit the other way */
    CHECK_NEAR(MOTION->speed.z, -1.224F, 1e-5F);
    while (MOTION->speed.z != 0.0F) {
        step(1);
        CHECK(++count < 300);
    }
    CHECK_INT(count, 125);
    CHECK_INT(MOTION->phase, 0x1000);
    CHECK_INT(CHILD(0)->ang.z, 0);
}

TEST(without_room_it_ends)
{
    for (room = 0; room < 2;) {
        int had = room;

        begin();
        room = had;
        step(1);
        CHECK_INT(destroyed, 1);
        CHECK_INT(given_back, had);
        CHECK_PTR(model.points, rest);
        room++;
    }
}

TEST(it_blinks_on_odd_frames)
{
    begin();
    chaos0_blink(2);
    CHECK_INT((int)paint.attrflags, (int)STEADY_FLAGS);
    chaos0_blink(3);
    CHECK_INT((int)(paint.attrflags & NJD_SA_MASK), (int)NJD_SA_ONE);
    CHECK_INT((int)(paint.attrflags & ~NJD_SA_MASK),
              (int)(STEADY_FLAGS & ~NJD_SA_MASK));
}

TEST(a_nodes_material_picks_its_color)
{
    static const struct {
        Uint32 flags;
        int color;
    } cases[] = {{0, -1},
                 {MATERIAL_BLINKS, 0},
                 {MATERIAL_SECOND_COLOR, 1},
                 {MATERIAL_BLINKS | MATERIAL_SECOND_COLOR, 1}};
    NJS_OBJECT object = {0};
    int i;

    begin();
    shown = NULL;
    chaos0_set_material(&object); /* it has no model */
    CHECK_PTR(shown, NULL);
    object.model = &model;
    for (i = 0; i < 4; i++) {
        shown = NULL;
        paint.attrflags = cases[i].flags;
        chaos0_set_material(&object);
        CHECK_PTR(shown,
                  cases[i].color < 0 ? NULL : &chaos.colors[cases[i].color]);
    }
}
