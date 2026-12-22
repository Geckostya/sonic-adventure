/* modules/sboard/rumble.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/rumble.c"

#include "src/smoke/smoke.h"

TEST(rumble_near_camera_runs)
{
    smoke_boot();
    rumble_near_camera((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
