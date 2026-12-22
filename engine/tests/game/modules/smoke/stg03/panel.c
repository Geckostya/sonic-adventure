/* modules/stg03/panel.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/panel.c"

#include "src/smoke/smoke.h"

TEST(twinkle_panel_step_runs)
{
    smoke_run(twinkle_panel_step, 60);
}
