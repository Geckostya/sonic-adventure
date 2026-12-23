/* modules/b_robo/erobo.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/erobo.c"

#include "src/smoke/smoke.h"

TEST(erobo_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    erobo_create();
    smoke_frames(60);
}

TEST(erobo_get_arm_end_runs)
{
    fault_zeros = 1;
    smoke_boot();
    erobo_get_arm_end(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(erobo_set_hand_shape_runs)
{
    fault_zeros = 1;
    smoke_boot();
    erobo_set_hand_shape(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(erobo_get_heading_runs)
{
    fault_zeros = 1;
    smoke_boot();
    erobo_get_heading();
    smoke_frames(60);
}
