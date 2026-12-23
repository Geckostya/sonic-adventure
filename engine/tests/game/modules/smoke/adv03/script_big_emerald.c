/* modules/adv03/script_big_emerald.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/script_big_emerald.c"

#include "src/smoke/smoke.h"

TEST(script_big_emerald_init_runs)
{
    smoke_boot();
    script_big_emerald_init();
    smoke_frames(60);
}

TEST(script_big_emerald_step_runs)
{
    smoke_boot();
    script_big_emerald_step(0);
    smoke_frames(60);
}
