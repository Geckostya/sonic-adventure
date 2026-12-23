/* modules/b_chaos2/event_modes.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos2/event_modes.c"

#include "src/smoke/smoke.h"

TEST(chaos2_event_melt_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos2_event_melt();
    smoke_frames(60);
}

TEST(chaos2_event_form_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos2_event_form();
    smoke_frames(60);
}

TEST(chaos2_event_action_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos2_event_action(1.0F);
    smoke_frames(60);
}
