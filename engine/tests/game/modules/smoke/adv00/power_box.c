/* modules/adv00/power_box.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/power_box.c"

#include "src/smoke/smoke.h"

TEST(power_box_init_runs)
{
    smoke_run(power_box_init, 60);
}
