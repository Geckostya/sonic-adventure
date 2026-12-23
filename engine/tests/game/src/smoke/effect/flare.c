/* src/effect/flare.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/flare.c"

#include "src/smoke/smoke.h"

TEST(flare_create_runs)
{
    smoke_boot();
    flare_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(flare_setup_runs)
{
    smoke_boot();
    flare_setup(smoke_placed(smoke_idle));
    smoke_frames(60);
}
