/* src/effect/hit.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/hit.c"

#include "src/smoke/smoke.h"

TEST(hit_create_runs)
{
    smoke_boot();
    hit_create((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(hit_create_from_runs)
{
    smoke_boot();
    hit_create_from((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(lightning_create_runs)
{
    smoke_boot();
    lightning_create((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
