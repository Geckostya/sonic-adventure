/* src/effect/wind.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/wind.c"

#include "src/smoke/smoke.h"

TEST(wind_set_runs)
{
    smoke_boot();
    wind_set(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(wind_stop_runs)
{
    smoke_boot();
    wind_stop();
    smoke_frames(60);
}

TEST(wind_get_force_runs)
{
    smoke_boot();
    wind_get_force((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
