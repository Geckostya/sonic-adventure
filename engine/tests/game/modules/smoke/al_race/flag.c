/* modules/al_race/flag.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/flag.c"

#include "src/smoke/smoke.h"

TEST(flag_init_runs)
{
    smoke_run(flag_init, 60);
}
