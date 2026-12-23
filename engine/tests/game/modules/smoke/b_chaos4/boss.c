/* modules/b_chaos4/boss.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos4/boss.c"

#include "src/smoke/smoke.h"

TEST(chaos4_set_shapes_runs)
{
    smoke_boot();
    chaos4_set_shapes(smoke_placed(smoke_idle)->work, 0);
    smoke_frames(60);
}

TEST(chaos4_create_runs)
{
    smoke_boot();
    chaos4_create();
    smoke_frames(60);
}
