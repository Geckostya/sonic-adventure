/* modules/stg05/missile.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/missile.c"

#include "src/smoke/smoke.h"

TEST(e100_missile_create_runs)
{
    smoke_boot();
    e100_missile_create((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
