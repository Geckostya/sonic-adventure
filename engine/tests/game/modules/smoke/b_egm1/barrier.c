/* modules/b_egm1/barrier.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/barrier.c"

#include "src/smoke/smoke.h"

TEST(fun_0c900bc0_runs)
{
    smoke_boot();
    fun_0c900bc0();
    smoke_frames(60);
}

TEST(egg_hornet_barrier_init_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_hornet_barrier_init((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(egg_hornet_barrier_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_hornet_barrier_step((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(egg_hornet_barrier_draw_runs)
{
    smoke_boot();
    egg_hornet_barrier_draw((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(egg_hornet_barrier_request_runs)
{
    smoke_boot();
    egg_hornet_barrier_request((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(egg_hornet_barrier_set_owner_runs)
{
    smoke_boot();
    egg_hornet_barrier_set_owner((void *)&smoke_zeros, smoke_placed(smoke_idle));
    smoke_frames(60);
}
