/* src/object/dash_panel.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/dash_panel.c"

#include "src/smoke/smoke.h"

TEST(dash_panel_step_runs)
{
    smoke_run(dash_panel_step, 60);
}
