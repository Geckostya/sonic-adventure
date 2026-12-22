/* modules/stg06/knock_back.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/knock_back.c"

#include "src/smoke/smoke.h"

TEST(sky_deck_knock_back_runs)
{
    smoke_boot();
    sky_deck_knock_back(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}
