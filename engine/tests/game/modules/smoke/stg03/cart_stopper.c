/* modules/stg03/cart_stopper.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/cart_stopper.c"

#include "src/smoke/smoke.h"

TEST(cart_stopper_start_runs)
{
    fault_zeros = 1;
    smoke_run(cart_stopper_start, 60);
}
