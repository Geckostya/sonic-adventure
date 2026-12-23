/* modules/b_egm1/music.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/music.c"

#include "src/smoke/smoke.h"

TEST(eggmobile1_music_start_runs)
{
    smoke_boot();
    eggmobile1_music_start();
    smoke_frames(60);
}

TEST(eggmobile1_music_stop_runs)
{
    smoke_boot();
    eggmobile1_music_stop();
    smoke_frames(60);
}
