/* modules/stg09/water_smoke.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/water_smoke.c"

#include "src/smoke/smoke.h"

TEST(water_smoke_create_runs)
{
    smoke_boot();
    water_smoke_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(water_smoke_create_from_runs)
{
    smoke_boot();
    water_smoke_create_from((void *)&smoke_zeros);
    smoke_frames(60);
}
