/* modules/b_egm2/cannons.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/cannons.c"

#include "src/smoke/smoke.h"

TEST(egg_walker_cannons_runs)
{
    fault_zeros = 1;
    smoke_run(egg_walker_cannons, 60);
}

TEST(egg_walker_cannons_init_runs)
{
    smoke_boot();
    egg_walker_cannons_init();
    smoke_frames(60);
}
