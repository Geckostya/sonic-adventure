/* modules/al_main/evolve.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/evolve.c"

#include "src/smoke/smoke.h"

TEST(alife_evolve_runs)
{
    smoke_boot();
    alife_evolve(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
