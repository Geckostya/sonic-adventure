/* modules/al_main/motion.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/motion.c"

#include "src/smoke/smoke.h"

TEST(alife_motion_init_runs)
{
    smoke_boot();
    alife_motion_init(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_motion_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_motion_step(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
