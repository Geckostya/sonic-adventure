/* modules/shooting/carrier.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/carrier.c"

#include "src/smoke/smoke.h"

TEST(carrier_step_runs)
{
    smoke_run(carrier_step, 60);
}
