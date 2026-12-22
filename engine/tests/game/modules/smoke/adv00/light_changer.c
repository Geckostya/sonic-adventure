/* modules/adv00/light_changer.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/light_changer.c"

#include "src/smoke/smoke.h"

TEST(light_changer_init_runs)
{
    smoke_run(light_changer_init, 60);
}
