/* modules/adv03/scene_change.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/scene_change.c"

#include "src/smoke/smoke.h"

TEST(scene_change_step_runs)
{
    smoke_run(scene_change_step, 60);
}
