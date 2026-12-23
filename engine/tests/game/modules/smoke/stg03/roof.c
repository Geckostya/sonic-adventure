/* modules/stg03/roof.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/roof.c"

#include "src/smoke/smoke.h"

TEST(roof_step_runs)
{
    smoke_run(roof_step, 60);
}
