/* modules/b_egm1/jets.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/jets.c"

#include "src/smoke/smoke.h"

TEST(egg_hornet_jets_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_hornet_jets_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(egg_hornet_jets_kill_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_hornet_jets_kill();
    smoke_frames(60);
}

TEST(fun_0c904188_runs)
{
    smoke_boot();
    fun_0c904188();
    smoke_frames(60);
}

TEST(egg_hornet_jets_set_mode_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_hornet_jets_set_mode(0);
    smoke_frames(60);
}

TEST(egg_hornet_jets_done_steps_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_hornet_jets_done_steps();
    smoke_frames(60);
}
