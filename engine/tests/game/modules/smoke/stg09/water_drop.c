/* modules/stg09/water_drop.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/water_drop.c"

#include "src/smoke/smoke.h"

TEST(water_drop_add_runs)
{
    fault_zeros = 1;
    smoke_boot();
    water_drop_add((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}
