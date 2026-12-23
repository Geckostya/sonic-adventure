/* modules/minicart/zone.c: the boxes that tell the race where a player is */
#include "check.h"

#include "minicart/zone.c"

#include "src/object/objects.h"

static const struct collision_list *given;

struct task *task_apply_desc(struct task *task, const struct task_desc *desc,
                             void *arg)
{
    CHECK_INT(desc->size, 1);
    CHECK_PTR(desc->draw, cart_zone_draw);
    task->step = desc->step;
    desc->init(task, arg);
    return task;
}

void object_collision_init(struct task *task, const struct collision_list *list,
                           const struct collision_kind *kind)
{
    given = list;
    CHECK_INT(kind->kind, COLLISION_OBJECT);
    collision_init(task, list->shapes, kind->kind, 1, 1);
}

void race_enter_zone(Sint8 zone)
{
    say("zone %d;", zone);
}

static void begin(void (*step)(struct task *task))
{
    world_begin();
    registers = 0;
    place(&WORK->scl, 3.0F, 4.0F, 5.0F);
    SELF->step = NULL;
    step(SELF);
}

TEST(each_reports_its_zone)
{
    static void (*const steps[3])(struct task *task) = {
        goal_zone_step, previous_zone_step, next_zone_step};
    int i;

    for (i = 0; i < 3; i++) {
        begin(steps[i]);
        SELF->step(SELF);
        CHECK_LOG("%s", "");
        CHECK_INT(registers, 1);
        touch(WORK->collision, &players[0].task);
        toucher.kind = COLLISION_PLAYER;
        SELF->step(SELF);
        CHECK_LOG("zone %d;", i);
    }
    CHECK_INT(stub_calls("collision_draw"), 0);
}

TEST(only_a_player_counts)
{
    int kind;

    begin(next_zone_step);
    for (kind = 0; kind < 8; kind++) {
        touch(WORK->collision, &players[0].task);
        toucher.kind = kind;
        SELF->step(SELF);
        CHECK_LOG("%s", kind == COLLISION_PLAYER ? "zone 2;" : "");
    }
    toucher.kind = COLLISION_PLAYER;
    WORK->collision->flags &= ~COLLISION_HIT;
    SELF->step(SELF);
    CHECK_LOG("%s", "");
    WORK->collision->flags |= COLLISION_HIT;
    WORK->collision->hit = NULL;
    SELF->step(SELF);
    CHECK_LOG("%s", "");
}

TEST(the_box_is_its_scale)
{
    struct collision_shape *shape;

    begin(goal_zone_step);
    CHECK_FLOAT(given->shapes[0].radius, 3.0F);
    CHECK_FLOAT(given->shapes[0].size_y, 4.0F);
    CHECK_FLOAT(given->shapes[0].size_z, 5.0F);
    shape = WORK->collision->shapes;
    place(&WORK->scl, 6.0F, 7.0F, 8.0F);
    SELF->step(SELF);
    CHECK_FLOAT(shape->radius, 3.0F);
    editing = TRUE;
    touch(WORK->collision, &players[0].task);
    toucher.kind = COLLISION_PLAYER;
    registers = 0;
    SELF->step(SELF);
    CHECK_FLOAT(shape->radius, 6.0F);
    CHECK_FLOAT(shape->size_y, 7.0F);
    CHECK_FLOAT(shape->size_z, 8.0F);
    CHECK_INT(registers, 0);
    CHECK_LOG("%s", "");
}

TEST(it_shows_in_the_editor_once_a_frame)
{
    begin(goal_zone_step);
    edit_mode = 1;
    SELF->step(SELF);
    CHECK_INT(stub_calls("collision_draw"), 1);
    frame_step = 1;
    SELF->step(SELF);
    CHECK_INT(stub_calls("collision_draw"), 1);
}
