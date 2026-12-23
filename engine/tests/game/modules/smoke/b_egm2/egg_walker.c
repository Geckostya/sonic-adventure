/* modules/b_egm2/egg_walker.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/egg_walker.c"

#include "src/smoke/smoke.h"

TEST(egg_walker_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_walker_create();
    smoke_frames(60);
}

TEST(egg_walker_legs_spent_runs)
{
    smoke_boot();
    egg_walker_legs_spent(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(egg_walker_aim_turret_runs)
{
    fault_zeros = 1;
    smoke_run(egg_walker_aim_turret, 60);
}
