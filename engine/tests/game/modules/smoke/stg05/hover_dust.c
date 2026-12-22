/* modules/stg05/hover_dust.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/hover_dust.c"

#include "src/smoke/smoke.h"

TEST(e100_hover_dust_runs)
{
    smoke_boot();
    e100_hover_dust(smoke_placed(smoke_idle)->work, 1.0F);
    smoke_frames(60);
}
