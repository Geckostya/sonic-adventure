/* modules/stg09/hook.c: a hook that pulls a player to a spot below it */
#include "check.h"

#include "stg09/hook.c"

#include "src/object/objects.h"

static struct task_work camera;
struct task_work *camera_work = &camera;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, 490010.0F);
    return leaves;
}

void casino_world_remove(struct task *task)
{
    say("gone;");
}

static NJS_VECTOR pulled;

void player_updraft(Sint8 player, Float x, Float y, Float z)
{
    place(&pulled, x, y, z);
    say("pull %d;", player);
}

static void begin(void)
{
    world_begin();
    place(&camera.pos, 10.0F, 20.0F, 30.0F);
    WORK->ang.x = WORK->ang.z = 5;
    WORK->ang.y = 0;
    hook_step(SELF);
    CHECK_PTR(SELF->step, hook_run);
    CHECK_INT(WORK->ang.x | WORK->ang.z, 0);
    WORK->collision->flags = 0;
    frame_step = 1;
    /* the spot is at 10, -10, 15 */
    place(&PLAYER(0)->pos, 10.0F, 10.0F, 15.0F);
    place(&player_motion[0]->speed, 0.0F, 0.0F, 0.0F);
}

static void hold(struct task *by)
{
    touch(WORK->collision, by);
    SELF->step(SELF);
}

TEST(it_pulls_who_touches_it)
{
    begin();
    SELF->step(SELF);
    CHECK_LOG("%s", "");
    hold(&players[0].task);
    CHECK_LOG("pull 0;");
    CHECK_VEC(pulled, 0.0F, -1.5F, 0.0F, 1e-5F);
    place(&PLAYER(1)->pos, 13.0F, -10.0F, 19.0F);
    place(&player_motion[1]->speed, 0.0F, 0.0F, 0.0F);
    hold(&players[1].task);
    CHECK_LOG("pull 1;");
    CHECK_VEC(pulled, -0.9F, 0.0F, -1.2F, 1e-5F);
    hold(&units[9].task); /* neither player */
    CHECK_LOG("%s", "");
    CHECK_INT(registers, 4);
}

TEST(it_never_pulls_up)
{
    begin();
    place(&PLAYER(0)->pos, 10.0F, -14.0F, 18.0F);
    hold(&players[0].task);
    CHECK_LOG("pull 0;");
    CHECK_VEC(pulled, 0.0F, 0.0F, -0.9F, 1e-5F);
}

TEST(it_turns_its_spot)
{
    begin();
    WORK->ang.y = 0x4000; /* the spot is at -5, -10, 30 */
    place(&PLAYER(0)->pos, -5.0F, -10.0F, 40.0F);
    hold(&players[0].task);
    CHECK_LOG("pull 0;");
    CHECK_VEC(pulled, 0.0F, 0.0F, -1.5F, 1e-3F);
}

TEST(it_lets_who_moves_away_go)
{
    begin();
    player_motion[0]->speed.y = 0.1F;
    hold(&players[0].task);
    CHECK_LOG("%s", "");
    player_motion[0]->speed.y = -0.1F;
    hold(&players[0].task);
    CHECK_LOG("pull 0;");
}

/* at 60 frames a second each frame has one step, and the hook does nothing */
TEST(it_never_pulls_on_a_frame_s_first_step)
{
    begin();
    frame_step = 0;
    hold(&players[0].task);
    CHECK_LOG("%s", "");
    CHECK_INT(registers, 1);
}

TEST(it_draws_near_and_in_view)
{
    begin();
    WORK->ang.y = 0x4000;
    camera.pos.x = 1010.0F;
    SELF->draw(SELF);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &hook_object);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-5F);
    camera.pos.x = 1011.0F;
    SELF->draw(SELF);
    camera.pos.x = 10.0F;
    out_of_view = TRUE;
    SELF->draw(SELF);
    CHECK_INT(draws, 1);
    CHECK_POPPED();
    SELF->destructor(SELF);
    CHECK_LOG("gone;");
}

TEST(it_leaves_and_waits_for_the_editor)
{
    begin();
    editing = TRUE;
    hold(&players[0].task);
    CHECK_LOG("%s", "");
    CHECK_INT(registers, 0);
    CHECK_INT(draws, 1);
    WORK->collision = NULL;
    hook_step(SELF);
    CHECK_PTR(WORK->collision, NULL);
    editing = FALSE;
    leaves = TRUE;
    SELF->step = NULL;
    hook_step(SELF);
    CHECK_PTR(SELF->step, NULL);
}
