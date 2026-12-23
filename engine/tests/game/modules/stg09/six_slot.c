/* modules/stg09/six_slot.c: a slot that scatters rings when it is hit */
#include "check.h"

#include "stg09/six_slot.c"

#include "src/object/objects.h"

static int scattered, knocks, dust, faces_made;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, RANGE);
    return leaves;
}

void ring_scatter(Float x, Float y, Float z, int count)
{
    CHECK_FLOAT(y, 14.0F);
    scattered = count;
}

void casino_knock_player_back(struct task_work *work)
{
    knocks++;
}

void casino_dust_toward_camera(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale,
                               Float inset)
{
    CHECK_FLOAT(speed->y, 0.1F);
    dust++;
}

void uv_shift_make(struct uv_shift *rows, int count)
{
    faces_made += count;
}

void uv_shift_free(struct uv_shift *rows, int count)
{
    faces_made -= count;
}

static void begin(void)
{
    world_begin();
    WORK->scl.y = 5.0F;
    WORK->scl.z = 10.0F;
    WORK->ang.x = 3;
    six_slot_step(SELF);
    CHECK_INT(WORK->ang.x, 0);
}

static void step(int steps)
{
    while (steps--) {
        SELF->step(SELF);
    }
}

static void hit(void)
{
    WORK->flags |= COLLISION_DAMAGED;
    step(1);
}

TEST(it_can_be_aimed_at_after_a_second)
{
    begin();
    step(60);
    CHECK_INT(WORK->collision->flags & COLLISION_TARGET, 0);
    step(1);
    CHECK(WORK->collision->flags & COLLISION_TARGET);
    step(300);
    CHECK(WORK->collision->flags & COLLISION_TARGET);
    hit();
    CHECK_INT(WORK->collision->flags & COLLISION_TARGET, 0);
}

TEST(four_hits_scatter_fewer_rings_each)
{
    int hits;

    begin();
    for (hits = 4; hits > 0; hits--) {
        hit();
        CHECK_INT(scattered, hits);
        CHECK_INT(WORK->flags & COLLISION_DAMAGED, 0);
    }
    CHECK_INT(knocks, 4);
    CHECK_INT(dust, 4);
    scattered = 0;
    hit();
    CHECK_INT(scattered, 0);
    CHECK_INT(knocks, 4);
    CHECK_LOG("sound %d;vibrate 0 6 30 0;sound %d;vibrate 0 6 30 0;"
              "sound %d;vibrate 0 6 30 0;sound %d;vibrate 0 6 30 0;",
              SE_ITEM, SE_ITEM, SE_ITEM, SE_ITEM);
}

TEST(spent_it_slows_and_keeps_its_face)
{
    int face;

    begin();
    HITS(WORK) = 0;
    step(100);
    face = FACE(WORK);
    CHECK_NEAR(WORK->scl.y, 5.0F * 0.1326F, 1e-2F);
    CHECK_INT(WORK->collision->flags & COLLISION_TARGET, 0);
    step(200);
    CHECK_INT(FACE(WORK), face);
}

TEST(its_face_changes_every_twelve_steps)
{
    int steps;

    begin();
    for (steps = 1; steps <= 96; steps++) {
        step(1);
        CHECK_INT(FACE(WORK), steps / 12 % 4);
    }
}

TEST(a_negative_wait_keeps_its_own_face)
{
    begin();
    WORK->scl.z = -1.0F;
    step(500);
    CHECK_INT(FACE(WORK), 0);
}

TEST(a_hit_speeds_its_top_five_fold)
{
    Angle before;

    begin();
    before = VARS(WORK)->spin;
    step(1);
    CHECK_INT(VARS(WORK)->spin - before, (int)(5.0F * ANGLE_PER_DEGREE));
    hit();
    before = VARS(WORK)->spin;
    step(1);
    CHECK_NEAR(VARS(WORK)->spin - before,
               5.0F * (1.0F + (4.0F * 0.985F)) * ANGLE_PER_DEGREE, 2.0F);
    CHECK_INT(WORK->collision->shapes[1].ang.y, VARS(WORK)->spin);
}

TEST(a_hit_makes_it_hop_once)
{
    Float top = 0.0F;
    int steps;

    begin();
    hit();
    for (steps = 1; VARS(WORK)->bob > 0.0F; steps++) {
        CHECK(steps < 100);
        if (VARS(WORK)->bob > top) {
            top = VARS(WORK)->bob;
        }
        step(1);
    }
    CHECK_NEAR(top, 3.69F, 0.05F);
    CHECK_INT(steps, 16);
    step(10);
    CHECK_FLOAT(VARS(WORK)->bob, 0.0F);
}

TEST(it_draws_its_top_above_its_body)
{
    begin();
    VARS(WORK)->bob = 10.0F;
    six_slot_draw(SELF);
    CHECK_INT(draws, 2);
    CHECK_VEC(drawn[0].at, 10.0F, 28.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[1].at, 10.0F, 38.0F, 30.0F, 1e-4F);
    CHECK_POPPED();
    out_of_view = TRUE;
    six_slot_draw(SELF);
    CHECK_INT(draws, 2);
}

TEST(each_slot_uses_the_faces_while_it_lasts)
{
    begin();
    CHECK_INT(faces_made, 3);
    SELF->destructor(SELF);
    CHECK_INT(faces_made, 0);
    leaves = TRUE;
    SELF->step = NULL;
    six_slot_step(SELF);
    CHECK_INT(faces_made, 0);
    CHECK_PTR(SELF->step, NULL);
}
