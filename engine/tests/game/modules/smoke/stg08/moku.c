/* modules/stg08/moku.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/moku.c"

#include "src/smoke/smoke.h"

TEST(moku_a_step_runs)
{
    smoke_run(moku_a_step, 60);
}

TEST(moku_b_step_runs)
{
    smoke_run(moku_b_step, 60);
}

TEST(moku_c_step_runs)
{
    smoke_run(moku_c_step, 60);
}

TEST(dry_a_step_runs)
{
    smoke_run(dry_a_step, 60);
}

TEST(dry_b_step_runs)
{
    smoke_run(dry_b_step, 60);
}
