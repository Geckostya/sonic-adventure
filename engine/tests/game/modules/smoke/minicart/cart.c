/* modules/minicart/cart.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/cart.c"

#include "src/smoke/smoke.h"

TEST(cart_step_runs)
{
    smoke_run(cart_step, 60);
}
