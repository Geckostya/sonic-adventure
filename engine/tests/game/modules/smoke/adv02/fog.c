/* modules/adv02/fog.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/fog.c"

#include "src/smoke/smoke.h"

TEST(jungle_fog_init_runs)
{
    smoke_boot();
    jungle_fog_init();
    smoke_frames(60);
}

TEST(jungle_fog_update_runs)
{
    smoke_boot();
    jungle_fog_update(1);
    smoke_frames(60);
}
