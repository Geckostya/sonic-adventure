/* modules/b_chaos0/fight.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos0/fight.c"

#include "src/smoke/smoke.h"

TEST(chaos0_attack_due_runs)
{
    smoke_boot();
    chaos0_attack_due(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, smoke_placed(smoke_idle)->work, 1.0F);
    smoke_frames(60);
}

TEST(chaos0_choose_attack_runs)
{
    smoke_boot();
    chaos0_choose_attack(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos0_arm_pose_runs)
{
    smoke_boot();
    chaos0_arm_pose(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos0_take_hit_runs)
{
    smoke_boot();
    chaos0_take_hit(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos0_set_shapes_runs)
{
    smoke_boot();
    chaos0_set_shapes(smoke_placed(smoke_idle)->work, 0);
    smoke_frames(60);
}
