/* modules/adv00/traffic.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/traffic.c"

#include "src/smoke/smoke.h"

TEST(traffic_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    traffic_start(0);
    smoke_frames(60);
}
