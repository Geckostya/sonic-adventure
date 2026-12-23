/* modules/stg06/edge_1.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/edge_1.c"

#include "src/smoke/smoke.h"

TEST(edge_1_start_runs)
{
    fault_zeros = 1;
    smoke_run(edge_1_start, 60);
}
