/* modules/adv03/script_e102_chaos.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/script_e102_chaos.c"

#include "src/smoke/smoke.h"

TEST(script_e102_chaos_init_runs)
{
    smoke_boot();
    script_e102_chaos_init();
    smoke_frames(60);
}

TEST(script_e102_chaos_step_runs)
{
    smoke_boot();
    script_e102_chaos_step(0);
    smoke_frames(60);
}
