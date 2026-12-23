/* modules/b_chaos0/rain.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos0/rain.c"

#include "src/smoke/smoke.h"

TEST(chaos0_rain_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos0_rain_start();
    smoke_frames(60);
}

TEST(chaos0_rain_stop_runs)
{
    smoke_boot();
    chaos0_rain_stop();
    smoke_frames(60);
}
