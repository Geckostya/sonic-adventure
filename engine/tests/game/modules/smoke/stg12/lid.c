/* modules/stg12/lid.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/lid.c"

#include "src/smoke/smoke.h"

TEST(shelter_lid_start_runs)
{
    smoke_run(shelter_lid_start, 60);
}
