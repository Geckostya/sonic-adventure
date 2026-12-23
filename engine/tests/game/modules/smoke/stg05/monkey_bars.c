/* modules/stg05/monkey_bars.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/monkey_bars.c"

#include "src/smoke/smoke.h"

TEST(monkey_bars_1_step_runs)
{
    smoke_run(monkey_bars_1_step, 60);
}

TEST(monkey_bars_2_step_runs)
{
    smoke_run(monkey_bars_2_step, 60);
}

TEST(monkey_bars_3_step_runs)
{
    smoke_run(monkey_bars_3_step, 60);
}

TEST(monkey_bars_6_step_runs)
{
    smoke_run(monkey_bars_6_step, 60);
}
