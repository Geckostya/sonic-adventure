/* modules/b_egm3/egg_viper.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): sprite_task_draw, egg_viper_tree_matrices, egg_viper_spline_init */
#include "check.h"

#include "b_egm3/egg_viper.c"

#include "src/smoke/smoke.h"

TEST(egg_viper_step_runs)
{
    smoke_run(egg_viper_step, 60);
}

TEST(egg_viper_needle_step_runs)
{
    fault_zeros = 1;
    smoke_run(egg_viper_needle_step, 60);
}

TEST(egg_viper_segment_step_runs)
{
    fault_zeros = 1;
    smoke_run(egg_viper_segment_step, 60);
}

TEST(fun_0c906930_runs)
{
    smoke_boot();
    fun_0c906930();
    smoke_frames(60);
}

TEST(egg_viper_arena_step_runs)
{
    fault_zeros = 1;
    smoke_run(egg_viper_arena_step, 60);
}

TEST(egg_viper_spline_point_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_viper_spline_point((void *)&smoke_zeros, 1.0F, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(egg_viper_angle_approach_runs)
{
    smoke_boot();
    egg_viper_angle_approach(0, 0, 0);
    smoke_frames(60);
}
