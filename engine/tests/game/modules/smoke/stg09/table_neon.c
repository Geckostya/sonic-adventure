/* modules/stg09/table_neon.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/table_neon.c"

#include "src/smoke/smoke.h"

TEST(table_neon_step_runs)
{
    smoke_run(table_neon_step, 60);
}

TEST(table_neon_wall_step_runs)
{
    fault_zeros = 1;
    smoke_run(table_neon_wall_step, 60);
}
