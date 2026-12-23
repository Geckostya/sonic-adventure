/* modules/al_race/palm.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/palm.c"

#include "src/smoke/smoke.h"

TEST(race_palm_init_runs)
{
    smoke_run(race_palm_init, 60);
}
