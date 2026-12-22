/* modules/al_race/gate.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/gate.c"

#include "src/smoke/smoke.h"

TEST(gates_create_runs)
{
    smoke_boot();
    gates_create();
    smoke_frames(60);
}

TEST(gate_get_spot_runs)
{
    smoke_boot();
    gate_get_spot((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(gate_get_far_side_runs)
{
    fault_zeros = 1;
    smoke_boot();
    gate_get_far_side((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(gates_all_passed_runs)
{
    smoke_boot();
    gates_all_passed();
    smoke_frames(60);
}
