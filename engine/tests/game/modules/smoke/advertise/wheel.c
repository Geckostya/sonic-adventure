/* modules/advertise/wheel.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/wheel.c"

#include "src/smoke/smoke.h"

TEST(wheel_count_runs)
{
    smoke_boot();
    wheel_count();
    smoke_frames(60);
}
