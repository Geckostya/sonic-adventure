/* modules/adv00/props.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/props.c"

#include "src/smoke/smoke.h"

TEST(prop_start_turned_runs)
{
    smoke_boot();
    prop_start_turned(smoke_placed(smoke_idle), (void *)&smoke_zeros, 1, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(prop_bottle_init_runs)
{
    smoke_run(prop_bottle_init, 60);
}

TEST(prop_container_init_runs)
{
    smoke_run(prop_container_init, 60);
}

TEST(prop_exit_init_runs)
{
    smoke_run(prop_exit_init, 60);
}

TEST(prop_chair_a_init_runs)
{
    smoke_run(prop_chair_a_init, 60);
}

TEST(prop_chair_b_init_runs)
{
    smoke_run(prop_chair_b_init, 60);
}

TEST(prop_fluorescent_init_runs)
{
    smoke_run(prop_fluorescent_init, 60);
}

TEST(prop_room_light_init_runs)
{
    smoke_run(prop_room_light_init, 60);
}
