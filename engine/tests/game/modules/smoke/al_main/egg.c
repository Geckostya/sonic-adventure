/* modules/al_main/egg.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/egg.c"

#include "src/smoke/smoke.h"

TEST(alife_egg_start_runs)
{
    smoke_run(alife_egg_start, 60);
}
