/* modules/b_chaos7/event_modes.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/event_modes.c"

#include "src/smoke/smoke.h"

TEST(chaos7_event_mode_1_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos7_event_mode_1();
    smoke_frames(60);
}

TEST(chaos7_event_mode_2_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos7_event_mode_2();
    smoke_frames(60);
}

TEST(chaos7_event_mode_13_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos7_event_mode_13();
    smoke_frames(60);
}

TEST(chaos7_event_mode_14_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos7_event_mode_14();
    smoke_frames(60);
}

TEST(chaos7_event_ray_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos7_event_ray(1.0F);
    smoke_frames(60);
}
