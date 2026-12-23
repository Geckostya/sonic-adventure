/* modules/stg12/dam.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/dam.c"

#include "src/smoke/smoke.h"

TEST(shelter_dam_start_runs)
{
    smoke_run(shelter_dam_start, 60);
}
