/* modules/adv02/station_panel.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/station_panel.c"

#include "src/smoke/smoke.h"

TEST(station_panel_step_runs)
{
    smoke_run(station_panel_step, 60);
}
