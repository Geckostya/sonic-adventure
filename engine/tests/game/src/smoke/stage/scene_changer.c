/* src/stage/scene_changer.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stage/scene_changer.c"

#include "src/smoke/smoke.h"

TEST(scene_changer_go_runs)
{
    smoke_boot();
    scene_changer_go(0);
    smoke_frames(60);
}

TEST(scene_changer_init_runs)
{
    smoke_run(scene_changer_init, 60);
}
