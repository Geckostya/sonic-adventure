/* modules/b_egm2/legs.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/legs.c"

#include "src/smoke/smoke.h"

TEST(egg_walker_glows_init_runs)
{
    smoke_boot();
    egg_walker_glows_init();
    smoke_frames(60);
}

TEST(egg_walker_glows_step_runs)
{
    smoke_run(egg_walker_glows_step, 60);
}

TEST(egg_walker_glows_redraw_runs)
{
    smoke_run(egg_walker_glows_redraw, 60);
}

TEST(egg_walker_stomp_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_walker_stomp_create(0);
    smoke_frames(60);
}
