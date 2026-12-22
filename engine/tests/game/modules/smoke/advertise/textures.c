/* modules/advertise/textures.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): textures_load, textures_release, textures_has */
#include "check.h"

#include "advertise/textures.c"

#include "src/smoke/smoke.h"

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

TEST(textures_switch_runs)
{
    fault_zeros = 1;
    smoke_boot();
    textures_switch(0);
    smoke_frames(60);
}
