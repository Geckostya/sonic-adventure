/* src/draw/motion.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "draw/motion.c"

#include "src/smoke/smoke.h"

TEST(motion_create_runs)
{
    smoke_boot();
    motion_create(smoke_placed(smoke_idle)->work, 0);
    smoke_frames(60);
}

TEST(motion_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    motion_step(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(motion_weld_runs)
{
    smoke_boot();
    motion_weld(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
