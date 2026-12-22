/* modules/adv03/script_sonic_fire.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/script_sonic_fire.c"

#include "src/smoke/smoke.h"

TEST(script_sonic_fire_init_runs)
{
    smoke_boot();
    script_sonic_fire_init();
    smoke_frames(60);
}

TEST(script_sonic_fire_step_runs)
{
    smoke_boot();
    script_sonic_fire_step(0);
    smoke_frames(60);
}
