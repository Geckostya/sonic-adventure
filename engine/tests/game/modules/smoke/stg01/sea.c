/* modules/stg01/sea.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/sea.c"

#include "src/smoke/smoke.h"

TEST(beach_sea_init_runs)
{
    fault_zeros = 1;
    smoke_run(beach_sea_init, 60);
}

TEST(beach_sea_add_ripple_runs)
{
    smoke_boot();
    beach_sea_add_ripple(smoke_placed(smoke_idle), 1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(beach_sea_get_height_runs)
{
    smoke_boot();
    beach_sea_get_height(smoke_placed(smoke_idle), 1.0F, 1.0F);
    smoke_frames(60);
}
