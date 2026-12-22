/* modules/adv00/shop1_chairs.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/shop1_chairs.c"

#include "src/smoke/smoke.h"

TEST(shop1_chairs_init_runs)
{
    smoke_run(shop1_chairs_init, 60);
}
