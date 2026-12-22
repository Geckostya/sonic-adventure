/* modules/b_egm1/flight.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/flight.c"

#include "src/smoke/smoke.h"

TEST(egg_hornet_face_player_runs)
{
    smoke_boot();
    egg_hornet_face_player(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(egg_hornet_face_player_unsigned_runs)
{
    smoke_boot();
    egg_hornet_face_player_unsigned(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(egg_hornet_diving_runs)
{
    smoke_boot();
    egg_hornet_diving(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(egg_hornet_flight_reset_runs)
{
    smoke_boot();
    egg_hornet_flight_reset(smoke_placed(smoke_idle), smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(egg_hornet_flight_step_runs)
{
    smoke_boot();
    egg_hornet_flight_step(smoke_placed(smoke_idle), smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}
