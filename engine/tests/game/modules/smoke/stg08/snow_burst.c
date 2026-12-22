/* modules/stg08/snow_burst.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/snow_burst.c"

#include "src/smoke/smoke.h"

TEST(snow_burst_create_runs)
{
    smoke_boot();
    snow_burst_create((void *)&smoke_zeros);
    smoke_frames(60);
}
