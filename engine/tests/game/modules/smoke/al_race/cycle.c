/* modules/al_race/cycle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/cycle.c"

#include "src/smoke/smoke.h"

TEST(cycles_create_runs)
{
    smoke_boot();
    cycles_create();
    smoke_frames(60);
}
