/* modules/al_race/scenery.c: the act's fixtures */
#include "check.h"

#include "al_race/scenery.c"

#include "src/object/objects.h"

static int act, race_kind, opened = -1;
static const void *flare;

Uint16 stage_get_stage_act(void)
{
    return 0x2300 | act;
}

int race_get_kind(int *kind)
{
    *kind = race_kind;
    return 1;
}

struct task *deal_create(Sint8 open)
{
    opened = open;
    return NULL;
}

struct task *task_create_desc(int level, const struct task_desc *desc,
                              void *arg)
{
    CHECK_INT(level, 3);
    desc->init(SELF, arg);
    return SELF;
}

struct task *task_create_desc_child(struct task *parent,
                                    const struct task_desc *desc, void *arg)
{
    CHECK_PTR(parent, SELF);
    if (desc == &flare_desc) {
        flare = arg;
    }
    return &MADE(0)->task;
}

TEST(the_hall_s_fixtures)
{
    world_begin();
    act = ACT_HALL;
    scenery_create();
    CHECK_INT(stub_calls("door_create"), 1);
    CHECK_INT(stub_calls("gates_create"), 1);
    CHECK_INT(stub_calls("sign_create"), 1);
    CHECK_INT(stub_calls("hall_lamps_create"), 1);
    CHECK_INT(stub_calls("streams_create"), 0);
    CHECK_INT(opened, -1);
    scenery_step(SELF);
    CHECK_LOG("step children;");
}

TEST(the_course_s_fixtures)
{
    int i;

    world_begin();
    act = ACT_COURSE;
    for (i = 0; i < 5; i++) {
        stub_reset();
        race_kind = i;
        opened = -1;
        flare = NULL;
        scenery_create();
        CHECK_INT(stub_calls("streams_create"), 1);
        CHECK_INT(stub_calls("course_lamps_create"), 1);
        CHECK_INT(stub_calls("cycles_create"), 1);
        CHECK_INT(stub_calls("course_model_create"), 1);
        CHECK_INT(stub_calls("door_create"), 0);
        CHECK_PTR(flare, &scenery_flare);
        CHECK_INT(opened, i == 1 || i == 4);
        CHECK_INT(stub_calls("ball_create"), i == 0);
        CHECK_INT(stub_calls("coconut_palm_create"), i == 4);
    }
}

TEST(things_are_added_while_it_stands)
{
    world_begin();
    act = 9;
    CHECK_PTR(scenery_add(&flare_desc, NULL), NULL);
    scenery_destroy();
    CHECK_LOG("%s", "");
    scenery_create();
    CHECK_PTR(scenery_add(&flare_desc, NULL), &MADE(0)->task);
    scenery_destroy();
    CHECK_LOG("kill;");
    CHECK_PTR(scenery_add(&flare_desc, NULL), NULL);
    scenery_destroy();
    CHECK_LOG("%s", "");
}

TEST(a_thing_takes_its_object_s_place)
{
    NJS_OBJECT object = {0};

    world_begin();
    WORK->ang.x = WORK->ang.y = WORK->ang.z = 5;
    object.pos[0] = 1.0F;
    object.pos[1] = 2.0F;
    object.pos[2] = 3.0F;
    scenery_place(WORK, &object);
    CHECK_VEC(WORK->pos, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_VEC(WORK->scl, 1.0F, 1.0F, 1.0F, 0.0F);
    CHECK_INT(WORK->ang.x | WORK->ang.y | WORK->ang.z, 0);
}
