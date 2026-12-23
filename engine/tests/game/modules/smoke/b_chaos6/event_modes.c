/* modules/b_chaos6/event_modes.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/event_modes.c"

#include "src/smoke/smoke.h"

TEST(chaos6_event_melt_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos6_event_melt();
    smoke_frames(60);
}

TEST(chaos6_event_form_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos6_event_form();
    smoke_frames(60);
}
