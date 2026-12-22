/* modules/al_main/cam_colli.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/cam_colli.c"

#include "src/smoke/smoke.h"

TEST(cam_colli_step_runs)
{
    smoke_run(cam_colli_step, 60);
}
