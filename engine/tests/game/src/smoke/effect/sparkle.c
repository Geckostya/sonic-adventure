/* src/effect/sparkle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/sparkle.c"

#include "src/smoke/smoke.h"

TEST(sparkle_create_runs)
{
    smoke_boot();
    sparkle_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 0);
    smoke_frames(60);
}

TEST(sparkle_create_glint_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sparkle_create_glint((void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}
