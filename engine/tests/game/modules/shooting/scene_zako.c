/* modules/shooting/scene_zako.c: a craft that flies its scene's path, its gun
 * and the gun's shots */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "shooting/scene_zako.c"
#undef rand

#define STEP scene_zako_step
#define FACE scene_zako_face
#define GUN_STEP zako_gun_step
#define NEAR_ACTION zako_near_action
#define FAR_ACTION zako_far_action
#define POINTS 30
#include "modules/shooting/scene_foe.h"

TEST(it_starts_ready_to_sound)
{
    begin();
    VARS->sounded = 1;
    WORK->mode = SCENE_INIT;
    foe_step(1);
    CHECK_INT(VARS->sounded, 0);
}

TEST(the_gun_aims_at_player_0)
{
    struct task_work *gun = &MADE(5)->body.work;

    begin();
    place(&gun->pos, 100.0F, 50.0F, 0.0F);
    place(&PLAYER(0)->pos, 130.0F, 90.0F, 0.0F);
    scene_gun_aim(gun);
    CHECK_VEC(gun->scl, 24.0F, 32.0F, 0.0F, 1e-4F);
    CHECK_NEAR(gun->ang.y, 0x4000, 1.0F);
    CHECK_NEAR(gun->ang.x, -9672.0F, 1.5F); /* 53 degrees up */
    place(&PLAYER(0)->pos, 100.0F, 50.0F, -7.0F);
    scene_gun_aim(gun);
    CHECK_VEC(gun->scl, 0.0F, 0.0F, -40.0F, 1e-4F);
    CHECK_NEAR(gun->ang.y, 0x8000, 1.0F);
    CHECK_INT(gun->ang.x, 0);
}

TEST(the_gun_draws_on_its_back)
{
    begin();
    fly();
    gun_step();
    draws = 0;
    WORK->mode = SCENE_FLY;
    WORK->ang.x = WORK->ang.y = WORK->ang.z = 0;
    place(&PLAYER(0)->pos, 130.0F, 50.0F, 0.0F);
    gun_step();
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &zako_gun_object);
    CHECK_VEC(drawn[0].at, 100.0F, 50.0F - 10.029136F, -3.864364F, 1e-3F);
    CHECK_VEC(drawn[0].z, 2.0F, 0.0F, 0.0F, 1e-3F);
    WORK->mode = SCENE_FALL; /* it stops drawing itself as the craft falls */
    gun_step();
    CHECK_INT(draws, 1);
    GUN->task.draw(&GUN->task); /* but not in a paused stage */
    CHECK_INT(draws, 2);
    frame_step = 1;
    GUN->task.draw(&GUN->task);
    CHECK_INT(draws, 2);
    CHECK_POPPED();
    GUN->task.destructor(&GUN->task);
    GUN->task.step(&GUN->task);
    CHECK_LOG("kill;step children;");
}

TEST(a_shot_flies_120_steps_and_hits_nothing)
{
    struct task *shot;
    struct task_work *work;
    int i;

    begin();
    shot = task_create_child(TASK_WORK, scene_shot_step, &GUN->task);
    work = shot->work;
    place(&GUN->body.work.pos, 7.0F, 0.0F, 0.0F);
    place(&GUN->body.work.scl, 1.0F, 2.0F, -3.0F);
    GUN->body.work.ang.y = 0x4000;
    shot->step(shot);
    CHECK_INT(draws, 0);
    place(&GUN->body.work.scl, 9.0F, 9.0F, 9.0F); /* it keeps its own way */
    for (i = 1; i <= 120; i++) {
        CHECK_INT(work->mode, GUN_RUN);
        shot->step(shot);
        CHECK_VEC(work->pos, 7.0F + i, 2.0F * i, -3.0F * i, 1e-3F);
    }
    CHECK_INT(draws, 120);
    CHECK_PTR(drawn[1].what, &gun_shot_object);
    CHECK_VEC(drawn[1].at, 8.0F, 2.0F, -3.0F, 1e-4F);
    CHECK_VEC(drawn[1].z, -1.0F, 0.0F, 0.0F, 1e-4F); /* turned back to front */
    CHECK_VEC(drawn[1].x, 0.0F, 0.0F, -1.0F, 1e-4F);
    CHECK_INT(registers, 0);
    CHECK_PTR(work->collision, NULL);
    CHECK_LOG("%s", "");
    shot->step(shot);
    CHECK_LOG("kill;");
    CHECK_POPPED();
}
