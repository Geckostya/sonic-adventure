/* src/object/switch.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/switch.c"

#include "src/smoke/smoke.h"

TEST(switch_step_runs)
{
    smoke_run(switch_step, 60);
}

TEST(switch_set_runs)
{
    smoke_boot();
    switch_set(0, 0);
    smoke_frames(60);
}

TEST(switch_is_on_runs)
{
    smoke_boot();
    switch_is_on(0);
    smoke_frames(60);
}

TEST(switch_reset_runs)
{
    smoke_boot();
    switch_reset();
    smoke_frames(60);
}
