/* modules/minicart/cart_dash_panel.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/cart_dash_panel.c"

#include "src/smoke/smoke.h"

TEST(cart_dash_panel_step_runs)
{
    fault_zeros = 1;
    smoke_run(cart_dash_panel_step, 60);
}
