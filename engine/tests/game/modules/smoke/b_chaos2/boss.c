/* modules/b_chaos2/boss.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos2/boss.c"

#include "src/smoke/smoke.h"

TEST(chaos2_set_shapes_runs)
{
    smoke_boot();
    chaos2_set_shapes(smoke_placed(smoke_idle)->work, 0);
    smoke_frames(60);
}

TEST(chaos2_create_runs)
{
    smoke_boot();
    chaos2_create();
    smoke_frames(60);
}
