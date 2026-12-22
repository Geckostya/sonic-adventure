/* modules/adv0130/tarai.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0130/tarai.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_tarai_step_runs)
{
    fault_zeros = 1;
    smoke_run(egg_carrier_tarai_step, 60);
}

TEST(tarai_ripple_step_runs)
{
    smoke_run(tarai_ripple_step, 60);
}

TEST(tarai_ripple_draw_runs)
{
    smoke_run(tarai_ripple_draw, 60);
}
