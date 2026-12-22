/* modules/adv00/shop2_radio.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/shop2_radio.c"

#include "src/smoke/smoke.h"

TEST(shop2_radio_init_runs)
{
    smoke_run(shop2_radio_init, 60);
}
