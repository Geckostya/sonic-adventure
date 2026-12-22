/* modules/adv02/master_emerald.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/master_emerald.c"

#include "src/smoke/smoke.h"

TEST(mystic_ruins_master_emerald_step_runs)
{
    fault_zeros = 1;
    smoke_run(mystic_ruins_master_emerald_step, 60);
}
