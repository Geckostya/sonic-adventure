/* modules/b_chaos0/wobble.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos0/wobble.c"

#include "src/smoke/smoke.h"

TEST(chaos0_blink_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos0_blink(1);
    smoke_frames(60);
}

TEST(chaos0_set_material_runs)
{
    smoke_boot();
    chaos0_set_material((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos0_wobble_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos0_wobble_step, 60);
}

TEST(chaos0_wobble_push_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos0_wobble_push(1.0F);
    smoke_frames(60);
}
