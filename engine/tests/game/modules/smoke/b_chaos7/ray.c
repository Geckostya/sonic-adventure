/* modules/b_chaos7/ray.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/ray.c"

#include "src/smoke/smoke.h"

TEST(chaos7_ray_start_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_ray_start, 60);
}

TEST(chaos7_ray_ripple_start_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_ray_ripple_start, 60);
}

TEST(chaos7_ray_flash_start_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_ray_flash_start, 60);
}
