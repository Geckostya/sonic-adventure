/* src/object/bridge.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt):
 * bridge_edit_draw, bridge_init, bridge_step_whole, bridge_step_broken,
 * bridge_collapse, bridge_draw_broken_task */
#include "check.h"

#include "object/bridge.c"

#include "src/smoke/smoke.h"

TEST(bridge_plank_step_runs)
{
    smoke_run(bridge_plank_step, 60);
}

#ifdef SA_US
TEST(bridge_plank_draw_runs)
{
    smoke_run(bridge_plank_draw, 60);
}
#endif
