/* modules/adv0100/lightning.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/lightning.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_lightning_step_runs)
{
    smoke_run(egg_carrier_lightning_step, 60);
}
