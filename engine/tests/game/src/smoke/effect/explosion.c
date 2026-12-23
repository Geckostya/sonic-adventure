/* src/effect/explosion.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/explosion.c"

#include "src/smoke/smoke.h"

TEST(explosion_create_runs)
{
    smoke_boot();
    explosion_create(smoke_placed(smoke_idle)->work, 1.0F);
    smoke_frames(60);
}

TEST(explosion_create_at_runs)
{
    smoke_boot();
    explosion_create_at(1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}
