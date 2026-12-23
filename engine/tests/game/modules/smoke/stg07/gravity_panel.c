/* modules/stg07/gravity_panel.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/gravity_panel.c"

#include "src/smoke/smoke.h"

TEST(panel_switch_step_runs)
{
    fault_zeros = 1;
    smoke_run(panel_switch_step, 60);
}

TEST(gravity_panel_step_runs)
{
    fault_zeros = 1;
    smoke_run(gravity_panel_step, 60);
}
