/* modules/adv01obj/puff.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv01obj/puff.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_puff_create_runs)
{
    smoke_boot();
    egg_carrier_puff_create((void *)&smoke_zeros);
    smoke_frames(60);
}
