/* modules/stg10/pursuit_camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#define camera_vars own_camera_vars
#define camera_mode own_camera_mode
#include "stg10/pursuit_camera.c"
#undef camera_vars
#undef camera_mode

#include "src/smoke/smoke.h"

TEST(pursuit_camera_step_runs)
{
    smoke_run(pursuit_camera_step, 60);
}
