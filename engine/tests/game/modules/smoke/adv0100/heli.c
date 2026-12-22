/* modules/adv0100/heli.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/heli.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_heli_step_runs)
{
    smoke_run(egg_carrier_heli_step, 60);
}

TEST(egg_carrier_heli_draw_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_carrier_heli_draw(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
