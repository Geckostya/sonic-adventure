/* modules/shooting/carrier_hodai.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/carrier_hodai.c"

#include "src/smoke/smoke.h"

TEST(carrier_hodai_step_runs)
{
    fault_zeros = 1;
    smoke_run(carrier_hodai_step, 60);
}
