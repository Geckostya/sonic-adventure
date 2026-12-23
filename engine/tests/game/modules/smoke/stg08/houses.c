/* modules/stg08/houses.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/houses.c"

#include "src/smoke/smoke.h"

TEST(house_a_step_runs)
{
    smoke_run(house_a_step, 60);
}

TEST(house_b_step_runs)
{
    smoke_run(house_b_step, 60);
}

TEST(house_c_step_runs)
{
    smoke_run(house_c_step, 60);
}

TEST(house_d_step_runs)
{
    smoke_run(house_d_step, 60);
}
