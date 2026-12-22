/* modules/adv0100/sky_deck.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/sky_deck.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_sky_deck_step_runs)
{
    smoke_run(egg_carrier_sky_deck_step, 60);
}
