/* modules/stg09/decor_arrow.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/decor_arrow.c"

#include "src/smoke/smoke.h"

TEST(decor_arrow_step_runs)
{
    smoke_run(decor_arrow_step, 60);
}
