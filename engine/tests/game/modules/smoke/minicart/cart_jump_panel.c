/* modules/minicart/cart_jump_panel.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/cart_jump_panel.c"

#include "src/smoke/smoke.h"

TEST(cart_jump_panel_step_runs)
{
    fault_zeros = 1;
    smoke_run(cart_jump_panel_step, 60);
}
