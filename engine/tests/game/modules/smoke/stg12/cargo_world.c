/* modules/stg12/cargo_world.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/cargo_world.c"

#include "src/smoke/smoke.h"

TEST(cargo_world_start_runs)
{
    smoke_boot();
    cargo_world_start();
    smoke_frames(60);
}
