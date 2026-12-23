/* modules/adv00/pole.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/pole.c"

#include "src/smoke/smoke.h"

TEST(pole_init_runs)
{
    smoke_run(pole_init, 60);
}
