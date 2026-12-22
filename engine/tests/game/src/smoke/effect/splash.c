/* src/effect/splash.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/splash.c"

#include "src/smoke/smoke.h"

TEST(splash_create_runs)
{
    smoke_boot();
    splash_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(splash_create_from_runs)
{
    smoke_boot();
    splash_create_from((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(ripple_create_runs)
{
    smoke_boot();
    ripple_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
