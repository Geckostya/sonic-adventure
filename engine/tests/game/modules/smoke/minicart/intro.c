/* modules/minicart/intro.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/intro.c"

#include "src/smoke/smoke.h"

TEST(intro_camera_start_runs)
{
    smoke_boot();
    intro_camera_start();
    smoke_frames(60);
}
