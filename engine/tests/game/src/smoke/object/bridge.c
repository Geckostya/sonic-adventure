/* src/object/bridge.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): bridge_init */
#include "check.h"

#include "object/bridge.c"

#include "src/smoke/smoke.h"

TEST(bridge_edit_draw_runs)
{
    fault_zeros = 1;
    smoke_boot();
    bridge_edit_draw(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(bridge_step_whole_runs)
{
    fault_zeros = 1;
    smoke_run(bridge_step_whole, 60);
}

TEST(bridge_step_broken_runs)
{
    fault_zeros = 1;
    smoke_run(bridge_step_broken, 60);
}

TEST(bridge_plank_step_runs)
{
    smoke_run(bridge_plank_step, 60);
}

TEST(bridge_collapse_runs)
{
    fault_zeros = 1;
    smoke_boot();
    bridge_collapse(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

#ifdef SA_US
TEST(bridge_plank_draw_runs)
{
    smoke_run(bridge_plank_draw, 60);
}
#endif

#ifdef SA_US
TEST(bridge_draw_broken_task_runs)
{
    fault_zeros = 1;
    smoke_run(bridge_draw_broken_task, 60);
}
#endif
