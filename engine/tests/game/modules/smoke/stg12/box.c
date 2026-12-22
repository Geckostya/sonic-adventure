/* modules/stg12/box.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/box.c"

#include "src/smoke/smoke.h"

TEST(shelter_box_step_runs)
{
    smoke_run(shelter_box_step, 60);
}
