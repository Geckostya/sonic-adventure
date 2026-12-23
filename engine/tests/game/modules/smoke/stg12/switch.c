/* modules/stg12/switch.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/switch.c"

#include "src/smoke/smoke.h"

TEST(shelter_switch_step_runs)
{
    smoke_run(shelter_switch_step, 60);
}

TEST(shelter_touch_box_step_runs)
{
    smoke_run(shelter_touch_box_step, 60);
}
