/* modules/stg12/dam_spill.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/dam_spill.c"

#include "src/smoke/smoke.h"

TEST(shelter_dam_spill_start_runs)
{
    fault_zeros = 1;
    smoke_run(shelter_dam_spill_start, 60);
}
