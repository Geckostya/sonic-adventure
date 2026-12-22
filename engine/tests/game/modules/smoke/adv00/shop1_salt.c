/* modules/adv00/shop1_salt.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/shop1_salt.c"

#include "src/smoke/smoke.h"

TEST(shop1_salt_step_runs)
{
    smoke_run(shop1_salt_step, 60);
}
