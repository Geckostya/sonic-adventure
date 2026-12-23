/* modules/b_chaos7/super.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/super.c"

#include "src/smoke/smoke.h"

TEST(super_aura_start_runs)
{
    fault_zeros = 1;
    smoke_run(super_aura_start, 60);
}

TEST(super_ball_follow_start_runs)
{
    smoke_run(super_ball_follow_start, 60);
}

TEST(super_ball_shrink_start_runs)
{
    smoke_run(super_ball_shrink_start, 60);
}

TEST(super_dash_start_runs)
{
    fault_zeros = 1;
    smoke_run(super_dash_start, 60);
}
