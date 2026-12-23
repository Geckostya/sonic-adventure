/* src/chaos/steer.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "chaos/steer.c"

#include "src/smoke/smoke.h"

TEST(chaos_steer_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos_steer(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos_face_player_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos_face_player(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos_angle_to_player_runs)
{
    smoke_boot();
    chaos_angle_to_player(smoke_placed(smoke_idle)->work, 0);
    smoke_frames(60);
}
