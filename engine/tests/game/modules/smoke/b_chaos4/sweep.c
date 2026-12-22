/* modules/b_chaos4/sweep.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos4/sweep.c"

#include "src/smoke/smoke.h"

TEST(chaos4_sweep_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos4_sweep(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos4_hide_tree_runs)
{
    smoke_boot();
    chaos4_hide_tree((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(chaos4_sweep_draw_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos4_sweep_draw(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(chaos4_sweep_shapes_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos4_sweep_shapes(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}
