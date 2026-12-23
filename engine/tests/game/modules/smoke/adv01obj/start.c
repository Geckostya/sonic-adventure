/* modules/adv01obj/start.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv01obj/start.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_place_player_runs)
{
    smoke_boot();
    egg_carrier_place_player(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}
