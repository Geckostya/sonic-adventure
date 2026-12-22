/* src/effect/brain.c: Chaos's brain */
#include "check.h"

#include "effect/brain.c"

#include "fakes/xmtrx.h"

static NJS_MATRIX stack[8];
static struct task task;
static struct task_work work, camera;
static int destroys, draws;
static Bool no_task;
static NJS_POINT3 at;
static NJS_SPRITE *sprite_drawn;
static Int frame_drawn, texture_drawn;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 2);
    if (no_task) {
        return NULL;
    }
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    task.step = step;
    return &task;
}

void task_destroy(struct task *of)
{
    destroys++;
}

static int source_now, destination_now;

void njColorBlendingMode(Int target, Int mode)
{
    *(target == NJD_SOURCE_COLOR ? &source_now : &destination_now) = mode;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    CHECK_INT(attr, NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA);
    CHECK_INT(source_now, NJD_COLOR_BLENDING_ONE);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_ONE);
    sprite_drawn = sprite;
    frame_drawn = n;
    texture_drawn = brain_frames[n].texid;
    njCalcPoint(NULL, &zero, &at);
    draws++;
}

static void setup(void)
{
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    memset(&camera, 0, sizeof camera);
    task.work = &work;
    camera_work = &camera;
    destroys = draws = frame_step = 0;
    no_task = FALSE;
    source_now = destination_now = -1;
    njInitMatrix(stack, 8, 0);
}

static void check_at(Float x, Float y, Float z)
{
    CHECK_NEAR(at.x, x, 0.001F);
    CHECK_NEAR(at.y, y, 0.001F);
    CHECK_NEAR(at.z, z, 0.001F);
}

TEST(a_brain_plays_once)
{
    int i;

    setup();
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    VARS(&work)->time.both = -1;
    brain_once_sprite.sx = brain_once_sprite.sy = 9.0F;
    for (i = 0; i < 32; i++) {
        brain_once_step(&task);
        CHECK_INT(draws, i + 1);
        CHECK_INT(texture_drawn, i / 2);
        CHECK_INT(destroys, 0);
    }
    CHECK_PTR(sprite_drawn, &brain_once_sprite);
    CHECK_INT(frame_drawn, 0);
    CHECK_FLOAT(brain_once_sprite.sx, 1.0F);
    CHECK_FLOAT(brain_once_sprite.sy, 1.0F);
    check_at(1.0F, 2.0F, 3.0F);
    CHECK_PTR(task.draw, brain_once_draw);
    CHECK_INT(_stack_size_, 1);
    frame_step = 1;
    task.draw(&task);
    CHECK_INT(draws, 32);
    frame_step = 0;
    brain_once_step(&task);
    CHECK_INT(destroys, 1);
    CHECK_INT(draws, 32);
}

TEST(a_brain_loops_at_its_point)
{
    static NJS_POINT3 follow = {10.0F, 20.0F, 30.0F};
    static const NJS_POINT3 offset = {1.0F, 2.0F, 3.0F};
    int i;

    setup();
    brain_shown = 0;
    CHECK_PTR(brain_create(NULL, 2.5F, &follow, &offset), &task);
    CHECK_INT(brain_shown, 1);
    CHECK_FLOAT(brain_sprite.sx, 2.5F);
    CHECK_FLOAT(brain_sprite.sy, 2.5F);
    task.step(&task);
    CHECK_PTR(task.draw, brain_draw);
    check_at(1.0F, 2.0F, 3.0F); /* it follows from its second step */
    for (i = 1; i < 70; i++) {
        task.step(&task);
        CHECK_INT(texture_drawn, (i / 2) % 16);
    }
    CHECK_PTR(sprite_drawn, &brain_sprite);
    CHECK_INT(frame_drawn, 1);
    check_at(11.0F, 22.0F, 33.0F);
    camera.ang.x = camera.ang.y = 0x4000;
    follow.x = 0.0F;
    task.step(&task);
    /* the offset turns with the camera, about x and then y */
    check_at(2.0F, 20.0F - 3.0F, 30.0F - 1.0F);
    CHECK_INT(_stack_size_, 1);
    draws = brain_shown = 0;
    task.step(&task);
    CHECK_INT(draws, 0);
    CHECK_INT(destroys, 0);
}

TEST(a_brain_with_nothing_to_follow)
{
    static const NJS_POINT3 offset = {0.0F, 0.0F, 0.0F};

    setup();
    brain_create(NULL, 1.0F, NULL, &offset);
    task.step(&task);
    work.pos.x = 5.0F;
    task.step(&task);
    check_at(5.0F, 0.0F, 0.0F);
    no_task = TRUE;
    brain_shown = 0;
    CHECK_PTR(brain_create(NULL, 1.0F, NULL, &offset), NULL);
    CHECK_INT(brain_shown, 1);
}
