/* modules/shooting/scene_renzako.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/scene_renzako.c"

#include "src/smoke/smoke.h"

TEST(scene_renzako_step_runs)
{
    fault_zeros = 1;
    smoke_run(scene_renzako_step, 60);
}
