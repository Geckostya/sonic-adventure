/* modules/al_main/behavior.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/behavior.c"

#include "src/smoke/smoke.h"

TEST(alife_go_to_place_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_go_to_place(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c901a0a_runs)
{
    smoke_boot();
    fun_0c901a0a(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_behave_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_behave(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_interrupt_runs)
{
    smoke_boot();
    alife_interrupt(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
