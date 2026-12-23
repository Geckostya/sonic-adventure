/* modules/al_race/body.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/body.c"

#include "src/smoke/smoke.h"

TEST(race_chao_face_target_runs)
{
    smoke_boot();
    race_chao_face_target(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_chao_angle_to_target_runs)
{
    smoke_boot();
    race_chao_angle_to_target(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_chao_clear_gait_runs)
{
    fault_zeros = 1;
    smoke_boot();
    race_chao_clear_gait(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_chao_lean_runs)
{
    smoke_boot();
    race_chao_lean(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_chao_show_runs)
{
    fault_zeros = 1;
    smoke_boot();
    race_chao_show(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
