/* modules/stg07/snake.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg07/snake.c"

#include "src/smoke/smoke.h"

TEST(fun_0c907520_runs)
{
    smoke_run(fun_0c907520, 60);
}

TEST(ruin_path_snake_step_runs)
{
    fault_zeros = 1;
    smoke_run(ruin_path_snake_step, 60);
}
