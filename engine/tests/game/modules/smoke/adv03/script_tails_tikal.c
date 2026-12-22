/* modules/adv03/script_tails_tikal.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/script_tails_tikal.c"

#include "src/smoke/smoke.h"

TEST(script_tails_tikal_init_runs)
{
    smoke_boot();
    script_tails_tikal_init();
    smoke_frames(60);
}

TEST(script_tails_tikal_step_runs)
{
    smoke_boot();
    script_tails_tikal_step(0);
    smoke_frames(60);
}
