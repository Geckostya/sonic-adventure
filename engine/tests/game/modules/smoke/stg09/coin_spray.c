/* modules/stg09/coin_spray.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/coin_spray.c"

#include "src/smoke/smoke.h"

TEST(coin_spray_add_runs)
{
    smoke_boot();
    coin_spray_add((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}
