/* src/effect/flare.c: the lens flare's task */
#include "check.h"

#include "effect/flare.c"

static struct task task;
static struct task_work work;
static const struct task_desc *asked;
static NJS_POINT3 *drawn;
static int draws, untimed;

struct task *task_create_desc(int level, const struct task_desc *desc,
                              void *arg)
{
    CHECK_INT(level, 4);
    asked = desc;
    desc->init(&task, arg);
    return &task;
}

struct task *task_apply_desc(struct task *of, const struct task_desc *desc,
                             void *arg)
{
    asked = desc;
    desc->init(of, arg);
    return of;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

void lens_draw(NJS_POINT3 *pos)
{
    CHECK_INT(untimed, 1);
    drawn = pos;
    draws++;
}

TEST(a_flare)
{
    static const NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

    task.work = &work;
    CHECK_PTR(flare_create(&pos), &task);
    CHECK_PTR(asked, &flare_desc);
    CHECK_INT(flare_desc.create, TASK_WORK);
    CHECK_INT(flare_desc.size, 0);
    CHECK_FLOAT(work.pos.x, 1.0F);
    CHECK_FLOAT(work.pos.y, 2.0F);
    CHECK_FLOAT(work.pos.z, 3.0F);
    asked = NULL;
    work.pos.x = 5.0F;
    CHECK_PTR(flare_setup(&task), &task);
    CHECK_PTR(asked, &flare_desc);
    CHECK_FLOAT(work.pos.x, 5.0F);
    frame_step = 0;
    frame_later_draws = FALSE;
    flare_desc.step(&task);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn, &work.pos);
    CHECK_INT(untimed, 0);
    frame_step = 1;
    flare_desc.step(&task);
    CHECK_INT(draws, 1);
    frame_later_draws = TRUE;
    flare_desc.step(&task);
    CHECK_INT(draws, 2);
    frame_step = 2;
    flare_desc.step(&task);
    CHECK_INT(draws, 2);
}
