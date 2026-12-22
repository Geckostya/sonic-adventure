/* modules/adv00/land_time.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/land_time.c"

#include "src/smoke/smoke.h"

TEST(land_time_set_runs)
{
    fault_zeros = 1;
    smoke_boot();
    land_time_set();
    smoke_frames(60);
}
