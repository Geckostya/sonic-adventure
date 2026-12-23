/* modules/stg05/walls.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/walls.c"

#include "src/smoke/smoke.h"

TEST(e100_near_surface_runs)
{
    smoke_boot();
    e100_near_surface((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(e100_push_from_walls_runs)
{
    smoke_boot();
    e100_push_from_walls((void *)&smoke_zeros, 1.0F, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
