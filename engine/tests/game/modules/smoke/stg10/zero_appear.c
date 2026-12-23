/* modules/stg10/zero_appear.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/zero_appear.c"

#include "src/smoke/smoke.h"

TEST(zero_appear_reset_runs)
{
    smoke_boot();
    zero_appear_reset();
    smoke_frames(60);
}

TEST(zero_appear_is_on_runs)
{
    smoke_boot();
    zero_appear_is_on(0);
    smoke_frames(60);
}

TEST(zero_appear_set_runs)
{
    smoke_boot();
    zero_appear_set(0);
    smoke_frames(60);
}
