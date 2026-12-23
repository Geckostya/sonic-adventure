/* modules/stg03/scenery.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/scenery.c"

#include "src/smoke/smoke.h"

TEST(twinkle_fence_1_step_runs)
{
    smoke_run(twinkle_fence_1_step, 60);
}

TEST(twinkle_fence_2_step_runs)
{
    smoke_run(twinkle_fence_2_step, 60);
}

TEST(twinkle_plant_1_step_runs)
{
    smoke_run(twinkle_plant_1_step, 60);
}

TEST(twinkle_plant_2_step_runs)
{
    smoke_run(twinkle_plant_2_step, 60);
}

TEST(twinkle_plant_3_step_runs)
{
    smoke_run(twinkle_plant_3_step, 60);
}

TEST(twinkle_plant_4_step_runs)
{
    smoke_run(twinkle_plant_4_step, 60);
}

TEST(twinkle_plant_5_step_runs)
{
    smoke_run(twinkle_plant_5_step, 60);
}

TEST(twinkle_plant_6_step_runs)
{
    smoke_run(twinkle_plant_6_step, 60);
}

TEST(twinkle_bow_window_step_runs)
{
    smoke_run(twinkle_bow_window_step, 60);
}

TEST(twinkle_girder_step_runs)
{
    smoke_run(twinkle_girder_step, 60);
}

TEST(twinkle_lamp_step_runs)
{
    fault_zeros = 1;
    smoke_run(twinkle_lamp_step, 60);
}

TEST(twinkle_candle_1_step_runs)
{
    smoke_run(twinkle_candle_1_step, 60);
}

TEST(twinkle_candle_2_step_runs)
{
    smoke_run(twinkle_candle_2_step, 60);
}

TEST(twinkle_flag_1_step_runs)
{
    fault_zeros = 1;
    smoke_run(twinkle_flag_1_step, 60);
}

TEST(twinkle_flag_2_step_runs)
{
    fault_zeros = 1;
    smoke_run(twinkle_flag_2_step, 60);
}

TEST(twinkle_flag_lamp_step_runs)
{
    fault_zeros = 1;
    smoke_run(twinkle_flag_lamp_step, 60);
}
