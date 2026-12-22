/* src/effect/sprite_pool.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/sprite_pool.c"

#include "src/smoke/smoke.h"

TEST(sprite_body_init_runs)
{
    smoke_boot();
    sprite_body_init((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sprite_body_move_runs)
{
    smoke_boot();
    sprite_body_move((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sprite_pool_add_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sprite_pool_add(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(sprite_pool_create_runs)
{
    smoke_boot();
    sprite_pool_create(1, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)smoke_noop);
    smoke_frames(60);
}
