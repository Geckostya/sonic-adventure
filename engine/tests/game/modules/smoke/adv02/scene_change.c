/* modules/adv02/scene_change.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/scene_change.c"

#include "src/smoke/smoke.h"

TEST(mystic_ruins_scene_change_step_runs)
{
    smoke_run(mystic_ruins_scene_change_step, 60);
}
