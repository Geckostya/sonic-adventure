/* modules/adv00/extinguisher.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/extinguisher.c"

#include "src/smoke/smoke.h"

TEST(extinguisher_init_runs)
{
    smoke_run(extinguisher_init, 60);
}
