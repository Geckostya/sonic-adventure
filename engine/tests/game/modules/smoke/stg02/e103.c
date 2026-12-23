/* modules/stg02/e103.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/e103.c"

#include "src/smoke/smoke.h"

TEST(e103_start_runs)
{
    fault_zeros = 1;
    smoke_run(e103_start, 60);
}

/* it makes its own record when it has none */
TEST(e103_start_without_a_record_runs)
{
    fault_zeros = 1;
    smoke_records = 0;
    smoke_run(e103_start, 60);
}
