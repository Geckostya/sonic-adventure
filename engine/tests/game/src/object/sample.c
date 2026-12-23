/* src/object/sample.c: the stand-ins for carried things */
#include "check.h"

#include "object/sample.c"

#include "src/object/objects.h"

static NJS_ARGB color = {5.0F, 5.0F, 5.0F, 5.0F};

Bool carry_set_kind(struct task_work *work, struct task_motion *motion,
                    enum carry_kind kind)
{
    CHECK_PTR(work, WORK);
    CHECK_PTR(motion, SELF->motion);
    say("kind %d;", kind);
    return TRUE;
}

void carry_step_small(struct task *task)
{
    say("small;");
}

void carry_step_large(struct task *task)
{
    say("large;");
}

void carry_step_still(struct task *task)
{
    /* the shake's draw comes first */
    CHECK_INT(draws, 1);
    say("still;");
}

void draw_highlight_near(struct task_work *work, Sint16 characters)
{
    CHECK_PTR(work, WORK);
    say("highlight %x;", (unsigned)(Uint16)characters);
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    color.a = a;
    color.r = r;
    color.g = g;
    color.b = b;
}

static const struct sample {
    void (*start)(struct task *task);
    int kind;
    Float up; /* its model's middle above it */
    Float across, tall; /* its model's scale */
    Float wide, narrow; /* its shapes' radii */
    const char *steps;
} samples[4] = {
    {sample_small_start, 4, 2.5F, 0.25F, 0.25F, 15.0F, 0.1F,
     "small;highlight ff;"},
    {sample_medium_start, 5, 5.0F, 0.5F, 0.5F, 18.2F, 2.6F,
     "large;highlight ff;"},
    {sample_large_start, 6, 15.0F, 1.5F, 1.5F, 22.0F, 12.6F,
     "large;highlight 80;"},
    {sample_shake_start, 7, 20.0F, 0.25F, 2.0F, 1.2F, 0.1F,
     "highlight ff;still;"},
};

static void begin(int i)
{
    world_begin();
    WORK->collision = NULL;
    draws = 0;
    samples[i].start(SELF);
}

TEST(each_sample_starts_as_its_kind)
{
    int i;

    for (i = 0; i < 4; i++) {
        begin(i);
        CHECK_LOG("kind %d;", samples[i].kind);
        CHECK_INT(WORK->collision->kind, COLLISION_OBJECT);
        CHECK_INT(WORK->collision->count, 2);
        CHECK_FLOAT(WORK->collision->shapes[0].radius, samples[i].wide);
        CHECK_FLOAT(WORK->collision->shapes[1].radius, samples[i].narrow);
        CHECK_PTR(MODEL(WORK)->object, &marker_cylinder_object);
        CHECK(SELF->destructor != NULL);
        SELF->destructor(SELF);
        editing = TRUE;
        begin(i);
        CHECK_LOG("kind %d;", samples[i].kind);
        CHECK_PTR(WORK->collision, NULL);
        editing = FALSE;
    }
}

TEST(each_sample_steps_and_draws)
{
    int i;

    for (i = 0; i < 4; i++) {
        const struct sample *sample = &samples[i];

        begin(i);
        world_log[0] = 0;
        WORK->ang.y = 0x4000;
        color.a = 5.0F;
        SELF->step(SELF);
        CHECK_LOG("%s", sample->steps);
        CHECK_INT(draws, 1);
        CHECK_PTR(drawn[0].what, &marker_cylinder_object);
        CHECK_VEC(drawn[0].at, 10.0F, 20.0F + sample->up, 30.0F, 1e-4F);
        CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -sample->across, 1e-4F);
        CHECK_VEC(drawn[0].y, 0.0F, sample->tall, 0.0F, 1e-4F);
        CHECK_VEC(drawn[0].z, sample->across, 0.0F, 0.0F, 1e-4F);
        CHECK_FLOAT(color.a, 0.0F);
        CHECK_FLOAT(color.r, 0.0F);
        CHECK_FLOAT(color.g, 0.0F);
        CHECK_FLOAT(color.b, 0.0F);
        CHECK_POPPED();
    }
}

TEST(a_sample_out_of_range_does_nothing)
{
    int i;

    for (i = 0; i < 4; i++) {
        begin(i);
        world_log[0] = 0;
        leaves = TRUE;
        SELF->step(SELF);
        CHECK_LOG("");
        CHECK_INT(draws, 0);
        leaves = FALSE;
    }
}

TEST(a_shake_moves_the_draw_alone)
{
    begin(3);
    place((NJS_POINT3 *)&SELF->motion->accel, 1.0F, 2.0F, 3.0F);
    SELF->step(SELF);
    CHECK_VEC(drawn[0].at, 11.0F, 42.0F, 33.0F, 1e-4F);
    CHECK_VEC(WORK->pos, 10.0F, 20.0F, 30.0F, 0.0F);
    begin(1);
    SELF->step(SELF);
    CHECK_VEC(drawn[0].at, 10.0F, 25.0F, 30.0F, 1e-4F);
}
