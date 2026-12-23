/* modules/sboard/sand_worm.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/sand_worm.c"

#include "src/smoke/smoke.h"

TEST(sand_worm_a_create_runs)
{
    smoke_boot();
    sand_worm_a_create();
    smoke_frames(60);
}

TEST(sand_worm_b_create_runs)
{
    smoke_boot();
    sand_worm_b_create();
    smoke_frames(60);
}

TEST(sand_worm_c_create_runs)
{
    smoke_boot();
    sand_worm_c_create();
    smoke_frames(60);
}

TEST(sand_worm_d_create_runs)
{
    smoke_boot();
    sand_worm_d_create();
    smoke_frames(60);
}
