/* modules/adv00/elevators.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/elevators.c"

#include "src/smoke/smoke.h"

TEST(lookout_elevator_init_runs)
{
    fault_zeros = 1;
    smoke_run(lookout_elevator_init, 60);
}

TEST(hotel_elevator_init_runs)
{
    fault_zeros = 1;
    smoke_run(hotel_elevator_init, 60);
}

TEST(highway_elevator_init_runs)
{
    fault_zeros = 1;
    smoke_run(highway_elevator_init, 60);
}

TEST(corridor_step_runs)
{
    smoke_run(corridor_step, 60);
}

TEST(twinkle_lights_start_runs)
{
    smoke_boot();
    twinkle_lights_start();
    smoke_frames(60);
}
