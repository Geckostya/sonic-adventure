/* modules/al_race/entry_button.c: the button that opens the race window */
#include "check.h"

#include "al_race/entry_button.c"

#include "things.h"

static NJS_OBJECT world[2];
static NJS_MODEL models[2];
static int copies, copies_left, unlit;
static Bool no_child;

NJS_OBJECT *object_world_copy(NJS_OBJECT *source)
{
    CHECK(source == &dat_0cbca5c8 || source == &dat_0cbca18c);
    return copies < copies_left ? &world[copies++] : NULL;
}

void object_world_add_sized(struct task *task, NJS_OBJECT *object, Sint32 flags,
                            Float scale)
{
    say("add %d;", flags & WORLD_MOVES ? 1 : 0);
}

void object_world_free(struct task *task, NJS_OBJECT *object)
{
    say("free %d;", (int)(object - world));
}

void object_world_place(NJS_OBJECT *object, struct task_work *work, Float scale)
{
    object->pos[1] = work->pos.y;
}

void object_force_clear(struct task_motion *force)
{
    place(&((struct task_force *)force)->speed, 0.0F, 0.0F, 0.0F);
}

struct task *task_create_desc_child(struct task *parent,
                                    const struct task_desc *desc, void *arg)
{
    if (no_child) {
        return NULL;
    }
    unit_init(MADE(1));
    MADE(1)->task.work->pos = parent->work->pos;
    return begin_thing(&MADE(1)->task, desc, arg);
}

void player_hold(Sint8 player)
{
    say("hold %d;", player);
}

void player_place_start(Sint8 player)
{
    say("start %d;", player);
}

int race_open_race_window(void)
{
    say("open;");
    return 1;
}

void draw_constant_attr(Uint32 and_attr, Uint32 or_attr)
{
    unlit = or_attr == NJD_FLAG_IGNORE_LIGHT;
    CHECK_INT(and_attr, unlit ? 0 : NJD_FLAG_IGNORE_LIGHT);
}

static void begin(void)
{
    static struct collision_shape shape;

    world_begin();
    dat_0cbca5c8.model = &models[0];
    dat_0cbca18c.model = &models[1];
    models[0].r = 4.0F;
    models[1].r = 5.0F;
    copies = 0;
    copies_left = 2;
    present[0] = TRUE;
    entry_button_init(SELF);
    CHECK_LOG("add 0;add 1;");
    if (WORK->collision) {
        WORK->collision->shapes = &shape;
        WORK->collision->flags = 0;
    }
    their_records[0].ground_task = NULL;
}

static void step(int count)
{
    while (count--) {
        world_log[0] = 0;
        entry_button_step(SELF);
    }
}

TEST(a_button_stands_on_its_base)
{
    begin();
    CHECK_FLOAT(BUTTON(SELF)->top, 20.0F);
    CHECK_NEAR(BUTTON(SELF)->bottom, 19.3F, 1e-5F);
    CHECK_FLOAT(BUTTON(SELF)->reach, 8.0F);
    CHECK_FLOAT(BASE(&MADE(1)->task)->reach, 10.0F);
    step(1);
    CHECK_LOG("step children;");
    CHECK_INT(registers, 1);
    MADE(1)->task.step(&MADE(1)->task);
    CHECK_INT(stub_calls("object_world_test_radius"), 2);
    entry_button_destroy(SELF);
    entry_base_destroy(&MADE(1)->task);
    CHECK_LOG("free 0;free 1;");
}

TEST(a_button_needs_its_parts)
{
    world_begin();
    dat_0cbca5c8.model = dat_0cbca18c.model = &models[0];
    entry_button_init(SELF);
    CHECK_LOG("kill;");
    copies_left = 1;
    no_child = TRUE;
    entry_button_init(SELF);
    CHECK_LOG("kill;");
    /* the base ends alone */
    no_child = FALSE;
    copies = 0;
    entry_button_init(SELF);
    CHECK_LOG("kill;add 1;");
}

TEST(a_button_sinks_under_player_0)
{
    int i;

    begin();
    WORK->collision->flags = COLLISION_HIT;
    step(1);
    CHECK_INT(BUTTON(SELF)->mode, BUTTON_UP);
    WORK->collision->flags = 0;
    their_records[0].ground_task = SELF;
    step(1);
    CHECK_INT(BUTTON(SELF)->mode, BUTTON_UP);
    WORK->collision->flags = COLLISION_HIT;
    step(1);
    CHECK_LOG("hold 0;step children;");
    step(1);
    CHECK_FLOAT(WORK->pos.y, 20.0F);
    CHECK_NEAR(((struct task_force *)SELF->force)->speed.y, -0.1F, 1e-5F);
    for (i = 0; BUTTON(SELF)->mode == BUTTON_SINKING; i++) {
        CHECK(i < 10);
        step(1);
    }
    CHECK(i == 6 || i == 7);
    CHECK_INT(BUTTON(SELF)->down, FALSE);
    step(1);
    CHECK_LOG("near 2;open;step children;");
    CHECK_FLOAT(WORK->pos.y, BUTTON(SELF)->bottom);
    CHECK_FLOAT(world[0].pos[1], WORK->pos.y);
    CHECK_FLOAT(((struct task_force *)SELF->force)->speed.y, 0.0F);
    CHECK_INT(unlit, TRUE);
}

TEST(a_button_rises_once_the_player_is_back)
{
    struct task *player;

    begin();
    player = player_get_task(0);
    BUTTON(SELF)->mode = BUTTON_WAIT;
    BUTTON(SELF)->down = TRUE;
    BUTTON(SELF)->y = BUTTON(SELF)->bottom;
    player->step = NULL;
    player->draw = entry_button_draw;
    step(3);
    CHECK_LOG("step children;");
    player->step = entry_button_step;
    player->draw = NULL;
    step(1);
    CHECK_LOG("step children;");
    player->draw = entry_button_draw;
    step(1);
    CHECK_LOG("start 0;step children;");
    CHECK_INT(stub_calls("pad_enable_player"), 1);
    CHECK_INT(unlit, FALSE);
    CHECK_INT(BUTTON(SELF)->mode, BUTTON_UP);
    step(1);
    CHECK_FLOAT(WORK->pos.y, 20.0F);
}

TEST(a_button_draws_over_its_base)
{
    begin();
    WORK->pos.y = 19.5F;
    draws = 0;
    entry_button_draw(SELF);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &models[0]);
    CHECK_VEC(drawn[0].at, 10.0F, 19.5F, 30.0F, 1e-5F);
    CHECK_PTR(drawn[1].what, &models[1]);
    CHECK_VEC(drawn[1].at, 10.0F, 20.0F, 30.0F, 1e-5F);
    CHECK_POPPED();
    frame_step = 1;
    entry_button_draw(SELF);
    CHECK_INT(draws, 2);
}

TEST(a_button_leaves_or_is_edited)
{
    begin();
    editing = TRUE;
    WORK->pos.y = 50.0F;
    step(1);
    CHECK_FLOAT(WORK->pos.y, 50.0F);
    CHECK_INT(registers, 0);
    MADE(1)->task.step(&MADE(1)->task);
    CHECK_INT(stub_calls("object_world_test_radius"), 0);
    CHECK_INT(draws, 2);
    editing = FALSE;
    leaves = TRUE;
    step(1);
    CHECK_INT(draws, 2);
}
