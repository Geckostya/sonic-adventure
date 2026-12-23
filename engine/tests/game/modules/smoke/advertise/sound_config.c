/* modules/advertise/sound_config.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/sound_config.c"

#include "src/smoke/smoke.h"

TEST(sound_config_open_runs)
{
    smoke_boot();
    sound_config_open();
    smoke_frames(60);
}

TEST(sound_config_close_runs)
{
    smoke_boot();
    sound_config_close();
    smoke_frames(60);
}

TEST(sound_config_set_runs)
{
    smoke_boot();
    sound_config_set(0);
    smoke_frames(60);
}

TEST(sound_config_get_runs)
{
    smoke_boot();
    sound_config_get();
    smoke_frames(60);
}
