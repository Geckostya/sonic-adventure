/* modules/adv00/shop2_box.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/shop2_box.c"

#include "src/smoke/smoke.h"

TEST(shop2_box_init_runs)
{
    smoke_run(shop2_box_init, 60);
}
