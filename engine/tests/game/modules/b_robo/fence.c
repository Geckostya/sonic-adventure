/* modules/b_robo/fence.c: the fence round ZERO's deck: its posts' fall, its
 * chains of light, its boxes, and its end in sparks and smoke */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <string.h>

#include "b_robo/fence.c"

#define OWN_TASK_KILL
#define CHILD_SHAPES 16
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#define TASK (&children[0].task)
#define FENCE (&ring.fence)
#define POST(i) (&FENCE->posts[i])

static union {
    void *pointer;
    Uint8 bytes[0x14000];
} models;
Uint8 *erobo_models = models.bytes;
NJS_TEXLIST *erobo_textures;
static union {
    struct fence fence;
    void *pointer;
} ring;
static NJS_MATRIX stack[16];
static int destroyed, bolts, puffs, posts_drawn, chains;
static Bool no_room;
static NJS_POINT3 bolt_at, post_at, post_top;
static Float puff_scale, chain_width;
static int chain_frame;

/* ---- the fakes ---------------------------------------------------------- */

void *heap_alloc(int size)
{
    CHECK_INT(size, (int)sizeof ring.fence);
    memset(&ring, 0xcd, sizeof ring);
    return no_room ? NULL : &ring;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, TASK);
    destroyed++;
}

#undef vector_unit_across
Float vector_unit_across(NJS_VECTOR *vector, NJS_VECTOR *out)
{
    Float scale =
        1.0F / njSqrt((vector->x * vector->x) + (vector->z * vector->z));

    out->x = vector->x * scale;
    out->z = vector->z * scale;
    return scale;
}

void erobo_lightning_create(NJS_POINT3 *pos, Float range)
{
    CHECK_FLOAT(range, 4.0F);
    bolt_at = *pos;
    bolts++;
}

void erobo_bomb_create(NJS_POINT3 *pos, Float range, Float scale)
{
    CHECK(pos != NULL);
    CHECK_FLOAT(range, 6.0F);
    puff_scale = scale;
    puffs++;
}

void erobo_chain_draw(NJS_POINT3 *from, NJS_POINT3 *to, int frame, int count,
                      Float scale)
{
    CHECK_INT(count, 1);
    CHECK_FLOAT(from->y, to->y); /* each runs level to its fellow */
    chain_frame = frame;
    chain_width = scale;
    chains++;
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 middle = {0.0F, 0.0F, 0.0F}, one = {0.0F, 1.0F, 0.0F};

    CHECK_PTR(object, models.bytes + 0x123d8);
    njCalcPoint(NULL, &middle, &post_at);
    njCalcPoint(NULL, &one, &post_top);
    posts_drawn++;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    (void)list;
    return 0;
}

void njColorBlendingMode(Int target, Int mode)
{
    (void)target;
    (void)mode;
}

/* ---- the setting -------------------------------------------------------- */

static void begin(void)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    destroyed = bolts = puffs = posts_drawn = chains = 0;
    no_room = FALSE;
    frame_step = 0;
    fence_task = NULL;
    roll_all(0.0F);
}

static void step(int count)
{
    while (count-- > 0) {
        TASK->step(TASK);
    }
}

/* a fence up and whole */
static void begin_whole(void)
{
    int steps;

    begin();
    erobo_fence_create();
    erobo_fence_start();
    for (steps = 0; steps == 0 || POST(0)->mode != POST_FULL; steps++) {
        CHECK(steps < 1000);
        step(1);
    }
    bolts = puffs = posts_drawn = chains = registered = 0;
}

/* ---- the making --------------------------------------------------------- */

TEST(the_posts_stand_evenly_round_the_deck)
{
    int i;

    begin();
    roll_all(0.5F);
    erobo_fence_create();
    CHECK_INT(TASK->work->collision->count, 16);
    CHECK_FLOAT(TASK->work->collision->radius, 1000.0F);
    CHECK_FLOAT(TASK->work->pos.z, -385.89F);
    for (i = 0; i < 8; i++) {
        CHECK_NEAR(POST(i)->pos.x, 190.0F * cosf((Float)i * 0.785398F), 1e-2F);
        CHECK_NEAR(POST(i)->pos.z,
                   -385.89F + (190.0F * sinf((Float)i * 0.785398F)), 1e-2F);
        CHECK_NEAR(POST(i)->pos.y, 1052.09F, 1e-2F);
        CHECK_INT(POST(i)->ang_y, 0x4000 + (i * 0x2000));
        CHECK_INT(POST(i)->mode, POST_START);
        CHECK_FLOAT(POST(i)->width, 0.0F);
        CHECK_INT(POST(i)->timer, 0);
    }
}

TEST(a_pair_of_boxes_stands_between_each_two_posts)
{
    int i;

    begin();
    erobo_fence_create();
    for (i = 0; i < 8; i++) {
        struct collision_shape *lower = &children[0].shapes[i];
        struct collision_shape *upper = lower + 8;
        Float x = upper->center.x, z = upper->center.z + 385.89F;
        Float in_x = lower->center.x, in_z = lower->center.z + 385.89F;
        Float turn = (Float)lower->ang.y * 3.14159265F / 32768.0F;
        Float half = ((Float)i + 0.5F) * 0.785398F;

        CHECK_NEAR(x, 175.54F * cosf(half), 0.05F);
        CHECK_NEAR(z, (175.54F * sinf(half)) + 0.28F, 0.05F);
        CHECK_NEAR(hypotf(x, z) - hypotf(in_x, in_z), 5.0F, 1e-2F);
        CHECK_NEAR(x * in_z, z * in_x, 1.0F); /* straight in */
        CHECK_FLOAT(lower->center.y, DECK_FLOOR_Y);
        CHECK_NEAR(upper->center.y, DECK_FLOOR_Y + 30.0F, 1e-3F);
        CHECK_INT(upper->ang.y, lower->ang.y);
        /* its length runs along the ring, either way round */
        CHECK_NEAR((cosf(turn) * cosf(half)) - (sinf(turn) * sinf(half)), 0.0F,
                   1e-3F);
    }
}

TEST(without_room_there_is_no_fence)
{
    begin();
    no_room = TRUE;
    erobo_fence_create();
    CHECK_INT(destroyed, 1);
    CHECK_PTR(fence_task, NULL);
    erobo_fence_start();
    erobo_fence_stop();
    no_tasks = TRUE;
    erobo_fence_create();
    CHECK_PTR(fence_task, NULL);
}

TEST(a_destroyed_fence_is_forgotten)
{
    begin();
    erobo_fence_create();
    CHECK_PTR(fence_task, TASK);
    TASK->destructor(TASK);
    CHECK_PTR(fence_task, NULL);
}

/* ---- the fall ----------------------------------------------------------- */

TEST(a_start_raises_the_posts_again)
{
    begin();
    erobo_fence_create();
    CHECK_PTR(TASK->step, NULL);
    CHECK_PTR(TASK->draw, fence_draw);
    erobo_fence_start();
    POST(3)->mode = POST_GONE;
    step(1);
    CHECK_INT(POST(3)->mode, POST_START);
    CHECK_INT(FENCE->active, TRUE);
    CHECK_INT(registered, 0);
    step(1);
    CHECK_INT(POST(3)->mode, POST_FALL);
    CHECK_INT(registered, 1); /* it hurts before the posts land */
}

TEST(a_post_falls_bounces_and_rests)
{
    struct fence_post post, next;
    int steps, bounces = 0;
    Float was;

    begin();
    memset(&post, 0, sizeof post);
    memset(&next, 0, sizeof next);
    post.mode = POST_FALL;
    post.pos.y = 1000.0F;
    post.ang_y = 0x4000;
    post_step(&post, &next);
    CHECK_NEAR(post.pos.y, 999.9F, 1e-3F);
    for (steps = 0; steps < 29; steps++) {
        post_step(&post, &next);
    }
    CHECK_NEAR(post.fall_speed, -3.0F, 1e-4F);
    post_step(&post, &next);
    CHECK_FLOAT(post.fall_speed, -3.0F); /* no faster */
    for (steps = 0; post.mode == POST_FALL; steps++) {
        CHECK(steps < 1000);
        was = post.fall_speed;
        post_step(&post, &next);
        CHECK(post.pos.y >= LAND_Y);
        if (was < 0.0F && post.fall_speed > 0.0F) {
            bounces++;
            CHECK_FLOAT(post.pos.y, LAND_Y);
            if (bounces == 1) {
                CHECK_NEAR(post.fall_speed, 1.5F, 1e-4F);
            }
        }
    }
    CHECK_INT(post.mode, POST_GROW);
    CHECK(bounces >= 3 && bounces <= 5);
    CHECK_FLOAT(post.fall_speed, 0.0F);
    CHECK_FLOAT(post.pos.y, LAND_Y);
    /* it faces a quarter turn on, so its ends lie along z */
    CHECK_NEAR(post.ends[0].x, -0.28F, 1e-3F);
    CHECK_NEAR(post.ends[0].y, LAND_Y + 20.4F, 1e-3F);
    CHECK_NEAR(post.ends[0].z, 4.94F, 1e-3F);
    CHECK_NEAR(post.ends[5].y, LAND_Y + 9.975F, 1e-3F);
    CHECK_NEAR(post.ends[5].z, -4.94F, 1e-3F);
}

/* ---- the chains --------------------------------------------------------- */

TEST(chains_widen_once_the_next_post_is_down)
{
    struct fence_post post, next;
    int steps;

    begin();
    memset(&post, 0, sizeof post);
    memset(&next, 0, sizeof next);
    post.mode = POST_GROW;
    next.mode = POST_FALL;
    post_step(&post, &next);
    CHECK_FLOAT(post.width, 0.0F);
    next.mode = POST_GROW;
    for (steps = 0; post.mode == POST_GROW; steps++) {
        CHECK(steps < 100);
        CHECK_NEAR(post.width, (Float)steps / 45.0F, 1e-4F);
        post_step(&post, &next);
    }
    CHECK_NEAR(steps, 45, 1.0F);
    CHECK_FLOAT(post.width, 1.0F);
    CHECK_INT(post.mode, POST_FULL);
    CHECK_INT(post.frame, steps + 1);
    frame_step = 1;
    post_step(&post, &next);
    CHECK_INT(post.frame, steps + 1);
    CHECK_INT(post.mode, POST_FULL); /* until the fence stops */
}

TEST(each_post_is_drawn_with_three_chains)
{
    begin_whole();
    POST(7)->frame = 40;
    fence_draw(TASK);
    CHECK_INT(posts_drawn, 8);
    CHECK_INT(chains, 24);
    CHECK_INT(chain_frame, 42); /* the last post's, back to the first */
    CHECK_FLOAT(chain_width, POST(7)->width);
    CHECK_NEAR(post_at.y, LAND_Y, 1e-3F);
    CHECK_NEAR(post_top.y, LAND_Y + 1.5F, 1e-3F);
    POST(2)->mode = POST_GONE;
    POST(4)->mode = POST_FALL;
    POST(7)->mode = POST_FALL;
    fence_draw(TASK);
    CHECK_INT(posts_drawn, 15);
    CHECK_INT(chains, 24 + 18); /* a gone post's still draw, at width 0 */
    frame_step = 1;
    fence_draw(TASK);
    CHECK_INT(posts_drawn, 15);
}

/* ---- the end ------------------------------------------------------------ */

TEST(a_stop_gives_each_post_its_own_wait)
{
    static const struct {
        Float share;
        int wait;
    } cases[] = {{0.0F, 1}, {0.5F, 15}, {0.999F, 29}};
    int i;

    for (i = 0; i < 3; i++) {
        begin_whole();
        roll_all(cases[i].share);
        erobo_fence_stop();
        CHECK_INT(FENCE->active, FALSE);
        CHECK_INT(POST(0)->timer, cases[i].wait);
        CHECK_INT(POST(7)->timer, cases[i].wait);
        step(cases[i].wait - 1);
        CHECK_INT(POST(0)->mode, POST_FULL);
        CHECK_INT(bolts, 0);
        step(1);
        CHECK_INT(POST(0)->mode, POST_SHRINK);
        CHECK_INT(bolts, 8);
        CHECK_INT(registered, 0);
    }
}

TEST(a_post_that_shrinks_crackles_then_smokes)
{
    struct fence_post post, next;
    int steps;

    begin();
    roll_all(0.5F);
    memset(&post, 0, sizeof post);
    memset(&next, 0, sizeof next);
    post.mode = POST_SHRINK;
    post.width = 1.0F;
    post.pos.y = 700.0F;
    for (steps = 0; post.mode == POST_SHRINK; steps++) {
        CHECK(steps < 200);
        post_step(&post, &next);
    }
    CHECK_NEAR(steps, 90, 1.0F);
    CHECK_FLOAT(post.width, 0.0F);
    CHECK_INT(bolts, steps);
    CHECK_FLOAT(bolt_at.y, 715.0F);
    CHECK_INT(puffs, 0);
    CHECK_INT(post.timer, 240);
    bolts = 0;
    for (steps = 0; post.mode == POST_SMOKE; steps++) {
        post_step(&post, &next);
    }
    CHECK_INT(steps, 240);
    CHECK_INT(bolts, 239); /* its last step crackles no more */
    CHECK_INT(puffs, 45);
    CHECK_NEAR(puff_scale, 0.65F, 1e-4F);
    post_step(&post, &next);
    CHECK_INT(post.mode, POST_GONE);
    CHECK_INT(puffs, 45);
    CHECK_INT(bolts, 239);
}

TEST(a_whole_fence_ends_with_no_post)
{
    int i;

    begin_whole();
    step(100);
    CHECK_INT(registered, 100);
    erobo_fence_stop();
    step(400);
    for (i = 0; i < 8; i++) {
        CHECK_INT(POST(i)->mode, POST_GONE);
    }
    posts_drawn = 0;
    fence_draw(TASK);
    CHECK_INT(posts_drawn, 0);
}
