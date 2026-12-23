/* modules/stg05/debris.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/debris.c"

#include "src/smoke/smoke.h"

TEST(debris_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    debris_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, (void *)&smoke_zeros);
    smoke_frames(60);
}
