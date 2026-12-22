/* modules/stg10/light_camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#define camera_vars own_camera_vars
#define camera_mode own_camera_mode
#include "stg10/light_camera.c"
#undef camera_vars
#undef camera_mode

#include "src/smoke/smoke.h"

TEST(light_camera_step_runs)
{
    smoke_run(light_camera_step, 60);
}
