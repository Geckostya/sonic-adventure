/* modules/adv03/master_emerald.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/master_emerald.c"

#include "src/smoke/smoke.h"

TEST(master_emerald_step_runs)
{
    smoke_run(master_emerald_step, 60);
}
