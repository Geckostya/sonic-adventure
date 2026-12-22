/* src/object/rocket.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): rocket_h_step,
 * rocket_v_step */
#include "check.h"

#include "object/rocket.c"

#include "src/smoke/smoke.h"

TEST(rocket_hs_step_runs)
{
    smoke_run(rocket_hs_step, 60);
}

TEST(rocket_vs_step_runs)
{
    smoke_run(rocket_vs_step, 60);
}

TEST(rocket_reset_runs)
{
    smoke_boot();
    rocket_reset();
    smoke_frames(60);
}
