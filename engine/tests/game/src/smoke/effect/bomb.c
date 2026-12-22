/* src/effect/bomb.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/bomb.c"

#include "src/smoke/smoke.h"

TEST(bomb_create_runs)
{
    smoke_boot();
    bomb_create((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
