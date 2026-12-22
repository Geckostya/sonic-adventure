/* modules/al_main/sparkle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/sparkle.c"

#include "src/smoke/smoke.h"

TEST(alife_sparkle_create_runs)
{
    smoke_boot();
    alife_sparkle_create((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(alife_sparkle_spiral_create_runs)
{
    smoke_boot();
    alife_sparkle_spiral_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_sparkle_gather_create_runs)
{
    smoke_boot();
    alife_sparkle_gather_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_sparkle_burst_create_runs)
{
    smoke_boot();
    alife_sparkle_burst_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_glitter_create_slow_runs)
{
    smoke_boot();
    alife_glitter_create_slow((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_glitter_create_runs)
{
    smoke_boot();
    alife_glitter_create((void *)&smoke_zeros);
    smoke_frames(60);
}
