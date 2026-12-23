/* modules/stg09/pinball_camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/pinball_camera.c"

#include "src/smoke/smoke.h"

TEST(pinball_camera_step_runs)
{
    smoke_run(pinball_camera_step, 60);
}
