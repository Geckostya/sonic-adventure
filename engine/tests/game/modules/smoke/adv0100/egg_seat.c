/* modules/adv0100/egg_seat.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/egg_seat.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_egg_seat_step_runs)
{
    smoke_run(egg_carrier_egg_seat_step, 60);
}
