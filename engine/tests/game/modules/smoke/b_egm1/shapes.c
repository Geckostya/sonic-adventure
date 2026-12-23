/* modules/b_egm1/shapes.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/shapes.c"

#include "src/smoke/smoke.h"

TEST(egg_hornet_shapes_turn_yzx_runs)
{
    smoke_boot();
    egg_hornet_shapes_turn_yzx(smoke_placed(smoke_idle)->work, 0);
    smoke_frames(60);
}

TEST(egg_hornet_shapes_enable_runs)
{
    smoke_boot();
    egg_hornet_shapes_enable(smoke_placed(smoke_idle)->work, 0);
    smoke_frames(60);
}

TEST(egg_hornet_shapes_init_runs)
{
    smoke_run(egg_hornet_shapes_init, 60);
}
