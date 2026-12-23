/* modules/stg04/fountain.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg04/fountain.c"

#include "src/smoke/smoke.h"

TEST(fountain_step_runs)
{
    fault_zeros = 1;
    smoke_run(fountain_step, 60);
}
