/* modules/stg04/shop_sign.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/shop_sign.c"

#include "src/smoke/smoke.h"

TEST(shop_sign_a_step_runs)
{
    smoke_run(shop_sign_a_step, 60);
}

TEST(shop_sign_b_step_runs)
{
    smoke_run(shop_sign_b_step, 60);
}
