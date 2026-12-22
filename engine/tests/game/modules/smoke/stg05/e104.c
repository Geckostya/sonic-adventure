/* modules/stg05/e104.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/e104.c"

#include "src/smoke/smoke.h"

TEST(e104_step_runs)
{
    fault_zeros = 1;
    smoke_run(e104_step, 60);
}

/* it makes its own record when it has none */
TEST(e104_step_without_a_record_runs)
{
    fault_zeros = 1;
    smoke_records = 0;
    smoke_run(e104_step, 60);
}
