/* modules/b_chaos4/util.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos4/util.c"

#include "src/smoke/smoke.h"

TEST(chaos4_turn_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos4_turn(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(chaos4_material_reset_runs)
{
    smoke_boot();
    chaos4_material_reset();
    smoke_frames(60);
}

TEST(chaos4_emeralds_create_runs)
{
    smoke_boot();
    chaos4_emeralds_create();
    smoke_frames(60);
}

TEST(chaos4_sprites_init_runs)
{
    smoke_boot();
    chaos4_sprites_init();
    smoke_frames(60);
}

TEST(chaos4_splash_create_runs)
{
    smoke_boot();
    chaos4_splash_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos4_hint_runs)
{
    smoke_boot();
    chaos4_hint();
    smoke_frames(60);
}

TEST(chaos4_hint_end_runs)
{
    smoke_boot();
    chaos4_hint_end();
    smoke_frames(60);
}
