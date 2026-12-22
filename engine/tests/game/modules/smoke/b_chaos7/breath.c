/* modules/b_chaos7/breath.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/breath.c"

#include "src/smoke/smoke.h"

TEST(chaos7_breath_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos7_breath_create((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos7_breath_light_start_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_breath_light_start, 60);
}
