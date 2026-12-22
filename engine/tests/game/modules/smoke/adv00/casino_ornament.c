/* modules/adv00/casino_ornament.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/casino_ornament.c"

#include "src/smoke/smoke.h"

TEST(casino_ornament_init_runs)
{
    fault_zeros = 1;
    smoke_run(casino_ornament_init, 60);
}
