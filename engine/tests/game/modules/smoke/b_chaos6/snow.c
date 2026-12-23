/* modules/b_chaos6/snow.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/snow.c"

#include "src/smoke/smoke.h"

TEST(chaos6_snow_create_from_runs)
{
    smoke_boot();
    chaos6_snow_create_from((void *)&smoke_zeros);
    smoke_frames(60);
}
