/* src/effect/pools.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/pools.c"

#include "src/smoke/smoke.h"

TEST(particle_create_pools_runs)
{
    smoke_boot();
    particle_create_pools();
    smoke_frames(60);
}
