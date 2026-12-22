/* src/effect/snow.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/snow.c"

#include "src/smoke/smoke.h"

TEST(snow_create_runs)
{
    smoke_boot();
    snow_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(snow_create_from_runs)
{
    smoke_boot();
    snow_create_from((void *)&smoke_zeros);
    smoke_frames(60);
}
