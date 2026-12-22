/* modules/advertise/textures.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/textures.c"

#include "src/smoke/smoke.h"

TEST(textures_load_runs)
{
    smoke_boot();
    textures_load((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(textures_release_runs)
{
    smoke_boot();
    textures_release((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(textures_init_runs)
{
    smoke_boot();
    textures_init();
    smoke_frames(60);
}

TEST(textures_release_all_runs)
{
    smoke_boot();
    textures_release_all();
    smoke_frames(60);
}

TEST(textures_load_screen_runs)
{
    fault_zeros = 1;
    smoke_boot();
    textures_load_screen(0);
    smoke_frames(60);
}

TEST(textures_has_runs)
{
    smoke_boot();
    textures_has((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(textures_switch_runs)
{
    fault_zeros = 1;
    smoke_boot();
    textures_switch(0);
    smoke_frames(60);
}
