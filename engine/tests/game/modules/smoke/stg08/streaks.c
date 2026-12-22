/* modules/stg08/streaks.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/streaks.c"

#include "src/smoke/smoke.h"

TEST(streaks_burst_runs)
{
    smoke_boot();
    streaks_burst((void *)&smoke_zeros, (void *)&smoke_zeros, 1, 1.0F);
    smoke_frames(60);
}

TEST(streaks_ring_runs)
{
    smoke_boot();
    streaks_ring((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 1, 1.0F);
    smoke_frames(60);
}
