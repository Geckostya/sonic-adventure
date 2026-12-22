/* modules/b_e101_r/missile.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101_r/missile.c"

#include "src/smoke/smoke.h"

TEST(e101_mk2_missiles_reset_runs)
{
    smoke_boot();
    e101_mk2_missiles_reset();
    smoke_frames(60);
}

TEST(e101_mk2_missiles_explode_runs)
{
    smoke_boot();
    e101_mk2_missiles_explode();
    smoke_frames(60);
}

TEST(e101_mk2_missile_create_runs)
{
    smoke_boot();
    e101_mk2_missile_create((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}
