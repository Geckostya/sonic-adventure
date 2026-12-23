/* src/object/iron_ball.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/iron_ball.c"

#include "src/smoke/smoke.h"

TEST(iron_ball_init_runs)
{
    fault_zeros = 1;
    smoke_run(iron_ball_init, 60);
}

TEST(iron_ball_jg_init_runs)
{
    smoke_run(iron_ball_jg_init, 60);
}
