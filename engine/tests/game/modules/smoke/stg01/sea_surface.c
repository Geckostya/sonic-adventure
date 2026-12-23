/* modules/stg01/sea_surface.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/sea_surface.c"

#include "src/smoke/smoke.h"

TEST(beach_sea_surface_create_runs)
{
    smoke_boot();
    beach_sea_surface_create(0);
    smoke_frames(60);
}

TEST(beach_sea_surface_remove_runs)
{
    fault_zeros = 1;
    smoke_boot();
    beach_sea_surface_remove();
    smoke_frames(60);
}
