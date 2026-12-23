/* modules/shooting/scene_renzako.c: a bigger craft that flies its scene's
 * path, with a gun nobody sees */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "shooting/scene_renzako.c"
#undef rand

#define STEP scene_renzako_step
#define FACE scene_renzako_face
#define GUN_STEP renzako_gun_step
#define NEAR_ACTION renzako_action
#define FAR_ACTION renzako_far_action
#define POINTS 50
#include "modules/shooting/scene_foe.h"

static int aims;

void scene_gun_aim(struct task_work *work)
{
    CHECK_PTR(work, &GUN->body.work);
    aims++;
}

TEST(its_gun_aims_unseen)
{
    begin();
    gun_step();
    CHECK_VEC(GUN->body.work.pos, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_PTR(GUN->task.draw, NULL);
    CHECK_INT(aims, 0);
    gun_step();
    CHECK_INT(aims, 1);
    WORK->mode = SCENE_WAIT;
    gun_step();
    CHECK_INT(aims, 1);
    CHECK_INT(draws, 0);
    GUN->task.destructor(&GUN->task); /* does nothing */
    CHECK_INT(GUN->body.work.mode, GUN_RUN);
    GUN->body.work.mode = GUN_GONE;
    world_log[0] = 0;
    GUN->task.step(&GUN->task);
    CHECK_LOG("destroy;");
}
