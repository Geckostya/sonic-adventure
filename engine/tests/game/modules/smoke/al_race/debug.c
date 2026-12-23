/* modules/al_race/debug.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/debug.c"

#include "src/smoke/smoke.h"

TEST(race_debug_step_runs)
{
    smoke_boot();
    race_debug_step((void *)&smoke_zeros);
    smoke_frames(60);
}
