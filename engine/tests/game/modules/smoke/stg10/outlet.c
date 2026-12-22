/* modules/stg10/outlet.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/outlet.c"

#include "src/smoke/smoke.h"

TEST(outlet_step_runs)
{
    smoke_run(outlet_step, 60);
}
