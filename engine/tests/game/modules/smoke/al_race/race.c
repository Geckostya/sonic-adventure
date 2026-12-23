/* modules/al_race/race.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/race.c"

#include "src/smoke/smoke.h"

TEST(alife_race_step_runs)
{
    smoke_run(alife_race_step, 60);
}
