/* modules/al_garden02/mine_cart.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_garden02/mine_cart.c"

#include "src/smoke/smoke.h"

TEST(mine_cart_step_runs)
{
    fault_zeros = 1;
    smoke_run(mine_cart_step, 60);
}
