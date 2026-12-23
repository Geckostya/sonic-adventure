/* src/effect/flame.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/flame.c"

#include "src/smoke/smoke.h"

TEST(flame_create_runs)
{
    smoke_boot();
    flame_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(flame_create_from_runs)
{
    smoke_boot();
    flame_create_from((void *)&smoke_zeros);
    smoke_frames(60);
}
