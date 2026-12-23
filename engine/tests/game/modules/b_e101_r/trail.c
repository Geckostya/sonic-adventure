/* modules/b_e101_r/trail.c: the rings of kept matrices and poses, and the
 * trails, the blur and the afterimages drawn from them */
#include "check.h"

#include <ninja.h>

#include "b_e101_r/e101_mk2.h"
#include "b_e101_r/files.h"
#include "b_e101_r/trail.h"
#include "draw/draw.h"
#include "draw/model.h"
#include "system/frame.h"
#include "system/port.h"
#include "system/task.h"
#include "system/util.h"

/* the disc's colors, which a test sets */
#define const
#include "b_e101_r/trail.c"
#undef const

#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define COPIES_DRAWN 8

static NJS_MATRIX stack[16];
static struct task boss;
static struct task_work body;
static struct e101_mk2 mk2;
static NJS_ACTION action;
static _Alignas(16) Uint8 models[SWAY_OBJECT + 16];
static struct copy {
    const void *shown;
    NJS_POINT3 at, along;
    Float a, r, g, b, frame, sway;
} copies[COPIES_DRAWN];
static Float alpha, red, green, blue;
static int drawn, untimed, destroyed;

/* ---- the fakes ---------------------------------------------------------- */

void task_destroy(struct task *task)
{
    CHECK(task != NULL);
    destroyed++;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    alpha = a;
    red = r;
    green = g;
    blue = b;
}

static struct copy *take(const void *shown)
{
    struct copy *copy = &copies[drawn++];

    CHECK(drawn <= COPIES_DRAWN);
    CHECK_INT(untimed, 1);
    copy->shown = shown;
    copy->at = placed(0.0F, 0.0F, 0.0F);
    copy->along = placed(1.0F, 0.0F, 0.0F);
    copy->a = alpha;
    copy->r = red;
    copy->g = green;
    copy->b = blue;
    return copy;
}

void draw_tree_like_ninja(NJS_OBJECT *object)
{
    take(object);
}

/* it calls the motion callback's work itself, on the node it moves */
void draw_action_like_ninja(NJS_ACTION *shown, Float frame)
{
    struct copy *copy = take(shown);
    NJS_POINT3 to;

    copy->frame = frame;
    njPushMatrix(&_unit_matrix_);
    pose_sway_node((NJS_OBJECT *)models);
    to = placed(0.0F, 0.0F, 0.0F);
    CHECK_FLOAT(to.z, 0.0F);
    pose_sway_node((NJS_OBJECT *)(models + SWAY_OBJECT));
    to = placed(0.0F, 0.0F, 0.0F);
    copy->sway = to.z;
    njPopMatrix(1);
}

static void begin(void)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&body, 0, sizeof body);
    memset(&mk2, 0, sizeof mk2);
    memset(poses, 0, sizeof poses);
    memset(trail_matrices, 0, sizeof trail_matrices);
    boss.work = &body;
    boss.extra = &mk2;
    e101_r_models = models;
    frame_step = frame_later_draws = 0;
    drawn = untimed = destroyed = 0;
    for (i = 0; i < 3; i++) {
        trail_colors[i].r = 1.0F;
        trail_colors[i].g = 0.5F;
        trail_colors[i].b = 0.1F * (Float)i;
    }
    e101_mk2_trails_reset(&boss);
    e101_mk2_poses_reset(&boss);
}

/* ---- the arms' trails --------------------------------------------------- */

/* keep count more matrices for arm, the nth at n along x */
static void keep(int arm, int first, int count)
{
    int i;

    for (i = first; i < first + count; i++) {
        NJS_MATRIX matrix;

        njUnitMatrix(&matrix);
        njTranslate(&matrix, (Float)i, (Float)arm, 0.0F);
        e101_mk2_trail_add(&mk2, &matrix, arm);
    }
}

TEST(a_trail_shows_every_other_matrix)
{
    static const Float fades[] = {0.8F, 0.6F, 0.4F, 0.1F};
    int count, i;

    begin();
    keep(0, 0, 40); /* more than the ring holds */
    keep(1, 100, 10);
    for (count = 0; count <= 4; count++) {
        drawn = 0;
        mk2.trail_copies[0] = count;
        mk2.trail_copies[1] = 3;
        e101_mk2_trail_draw(&mk2, 0, 2);
        CHECK_INT(drawn, count);
        for (i = 0; i < count; i++) {
            Float fade = fades[4 - count + i];
            Float scale = 1.1F + (0.04F * (Float)i);

            CHECK_PTR(copies[i].shown, &e101_mk2_trail_0_object);
            CHECK_AT(copies[i].at, 37.0F - (2.0F * (Float)i), 0.0F, 0.0F);
            CHECK_NEAR(copies[i].along.x - copies[i].at.x, scale, 1e-4F);
            CHECK_FLOAT(copies[i].a, fade);
            CHECK_FLOAT(copies[i].r, fade);
            CHECK_FLOAT(copies[i].g, fade * 0.5F);
            CHECK_NEAR(copies[i].b, fade * 0.2F, 1e-6F);
        }
    }
    drawn = 0;
    e101_mk2_trail_draw(&mk2, 1, 0);
    CHECK_INT(drawn, 3);
    CHECK_PTR(copies[0].shown, &e101_mk2_trail_1_object);
    CHECK_AT(copies[2].at, 103.0F, 1.0F, 0.0F);
}

TEST(a_trail_wraps_round_its_ring)
{
    begin();
    keep(0, 1, 33); /* the newest lies in slot 1 */
    mk2.trail_copies[0] = 4;
    e101_mk2_trail_draw(&mk2, 0, 0);
    CHECK_FLOAT(copies[0].at.x, 31.0F);
    CHECK_FLOAT(copies[3].at.x, 25.0F);
    e101_mk2_trails_reset(&boss);
    keep(0, 50, 1);
    CHECK_INT(trail_heads[0], 1);
}

TEST(copies_come_and_go_on_even_steps)
{
    Sint32 count = 0;
    int i;

    begin();
    mk2.flags = 0x30;
    for (i = 0; i < 12; i++) {
        mk2.steps = i;
        e101_mk2_trail_grow(&mk2, 0x10, &count);
        CHECK_INT(count, i / 2 + 1 > 4 ? 4 : i / 2 + 1);
    }
    for (i = 0; i < 12; i++) {
        mk2.steps = i;
        e101_mk2_trail_grow(&mk2, 0x40, &count);
        CHECK_INT(count, 4 - i / 2 - 1 < 0 ? 0 : 4 - i / 2 - 1);
    }
}

TEST(copies_draw_when_a_frame_does)
{
    static const struct {
        int step, later, drawn;
    } cases[] = {{0, 0, 1}, {1, 0, 0}, {1, 1, 1}, {2, 1, 0}};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        mk2.trail_copies[0] = mk2.blur_copies = 1;
        frame_step = cases[i].step;
        frame_later_draws = cases[i].later;
        e101_mk2_trail_draw(&mk2, 0, 0);
        CHECK_INT(drawn, cases[i].drawn);
        e101_mk2_blur_draw(&mk2, &action);
        CHECK_INT(drawn, 2 * cases[i].drawn);
        CHECK_INT(untimed, 0);
    }
}

/* ---- the blur ----------------------------------------------------------- */

static void pose(int i)
{
    body.pos.x = (Float)i;
    mk2.motion.frame = 10.0F * (Float)i;
    mk2.sway = 0.5F * (Float)i;
}

TEST(a_blur_shows_every_other_pose)
{
    static const Float alphas[] = {0.4F, 0.3F, 0.2F, 0.1F};
    int count, i;

    begin();
    for (i = 0; i < 40; i++) {
        pose(i);
        e101_mk2_pose_add(&boss);
    }
    for (count = 0; count <= 4; count++) {
        drawn = 0;
        mk2.blur_copies = count;
        e101_mk2_blur_draw(&mk2, &action);
        CHECK_INT(drawn, count);
        for (i = 0; i < count; i++) {
            Float at = 37.0F - (2.0F * (Float)i);

            CHECK_PTR(copies[i].shown, &action);
            CHECK_AT(copies[i].at, at, 0.0F, 0.0F);
            CHECK_FLOAT(copies[i].frame, at * 10.0F);
            CHECK_FLOAT(copies[i].sway, at * 0.5F);
            CHECK_FLOAT(copies[i].a, alphas[4 - count + i]);
            CHECK_FLOAT(copies[i].r, copies[i].a);
            CHECK_FLOAT(copies[i].b, copies[i].a);
            CHECK_NEAR(copies[i].along.x - copies[i].at.x,
                       1.0F + (0.04F * (Float)i), 1e-4F);
        }
    }
}

TEST(a_reset_fills_the_ring_with_him)
{
    int i;

    begin();
    pose(7);
    body.ang.y = 0x1000;
    mk2.pitch = 1;
    mk2.roll = 2;
    e101_mk2_poses_reset(&boss);
    CHECK_INT(pose_head, 0);
    for (i = 0; i < 32; i++) {
        CHECK_FLOAT(poses[i].pos.x, 7.0F);
        CHECK_INT(poses[i].ang.y, 0x1000);
        CHECK_INT(poses[i].pitch, 1);
        CHECK_INT(poses[i].roll, 2);
        CHECK_FLOAT(poses[i].frame, 0.0F);
        CHECK_FLOAT(poses[i].sway, 0.0F);
    }
}

TEST(a_warp_fills_nine_slots)
{
    int i;

    begin();
    pose(1);
    for (i = 0; i < 3; i++) {
        e101_mk2_pose_add(&boss);
    }
    pose(9);
    e101_mk2_pose_add_warping(&boss);
    CHECK_INT(pose_head, 4);
    for (i = 0; i < 32; i++) {
        /* slots 4 down to 0, and 31 down to 28 */
        CHECK_INT(poses[i].pos.x == 9.0F, i <= 4 || i >= 28);
        CHECK_INT(poses[i].sway == 4.5F, i <= 4 || i >= 28);
    }
}

TEST(a_pose_turns_as_he_did)
{
    static const struct {
        Angle roll, pitch;
        struct angles ang;
        NJS_POINT3 along;
    } cases[] = {{0, 0, {0, 0, 0}, {1.0F, 0.0F, 0.0F}},
                 {0x4000, 0, {0, 0, 0}, {0.0F, 1.0F, 0.0F}},
                 {0, 0, {0, 0x4000, 0}, {0.0F, 0.0F, 1.0F}}, /* turned back */
                 {0, 0, {0, 0, 0x4000}, {0.0F, 1.0F, 0.0F}},
                 {0, 0x4000, {0, 0, 0x4000}, {0.0F, 0.0F, 1.0F}},
                 {0x4000, 0x4000, {0, 0, 0x4000}, {0.0F, 0.0F, 1.0F}},
                 {0, 0, {0x4000, 0, 0}, {1.0F, 0.0F, 0.0F}}};
    int i;

    for (i = 0; i < 7; i++) {
        begin();
        body.pos.y = 5.0F;
        mk2.roll = cases[i].roll;
        mk2.pitch = cases[i].pitch;
        body.ang = cases[i].ang;
        e101_mk2_poses_reset(&boss);
        mk2.blur_copies = 1;
        e101_mk2_blur_draw(&mk2, &action);
        CHECK_AT(copies[0].at, 0.0F, 5.0F, 0.0F);
        CHECK_AT(copies[0].along, cases[i].along.x, 5.0F + cases[i].along.y,
                 cases[i].along.z);
    }
}

/* ---- the afterimages ---------------------------------------------------- */

TEST(an_afterimage_grows_and_fades)
{
    Float scale = 1.0F;
    int i;

    begin();
    for (i = 1; i <= 3; i++) {
        pose(i);
        e101_mk2_pose_add(&boss);
    }
    e101_mk2_afterimage_create(&mk2, &action);
    for (i = 1; i <= 9; i++) {
        drawn = 0;
        scale *= 1.05F;
        STEP_CHILD(0);
        CHECK_INT(drawn, 1);
        CHECK_AT(copies[0].at, 2.0F, 0.0F, 0.0F); /* the pose before */
        CHECK_FLOAT(copies[0].frame, 20.0F);
        CHECK_FLOAT(copies[0].sway, 1.0F);
        CHECK_NEAR(copies[0].a, 0.5F - (0.05F * (Float)i), 1e-5F);
        CHECK_NEAR(copies[0].along.x - copies[0].at.x, scale, 1e-3F);
    }
    while (killed == 0) {
        CHECK(i++ < 12);
        STEP_CHILD(0);
    }
}

TEST(an_afterimage_wraps_round_the_ring)
{
    begin();
    e101_mk2_afterimage_create(&mk2, &action);
    CHECK_PTR(((struct afterimage *)children[0].task.extra)->pose, &poses[31]);
}

TEST(without_room_there_is_none)
{
    begin();
    no_memory = TRUE;
    e101_mk2_afterimage_create(&mk2, &action);
    CHECK_INT(destroyed, 1);
    no_tasks = TRUE;
    e101_mk2_afterimage_create(&mk2, &action);
    CHECK_INT(destroyed, 1);
}
