/* modules/shooting/boss.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/boss.c"

#include "src/smoke/smoke.h"

TEST(boss_step_runs)
{
    fault_zeros = 1;
    smoke_run(boss_step, 60);
}

TEST(boss_frost_breathe_runs)
{
    smoke_run(boss_frost_breathe, 60);
}

TEST(boss_face_other_runs)
{
    smoke_boot();
    boss_face_other(smoke_placed(smoke_idle)->work, 0);
    smoke_frames(60);
}
