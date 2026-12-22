/* src/chaos/steer.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): chaos_steer,
 * chaos_face_player */
#include "check.h"

#include "chaos/steer.c"

#include "src/smoke/smoke.h"

TEST(chaos_angle_to_player_runs)
{
    smoke_boot();
    chaos_angle_to_player(smoke_task(smoke_idle)->work, 0);
    smoke_frames(60);
}
