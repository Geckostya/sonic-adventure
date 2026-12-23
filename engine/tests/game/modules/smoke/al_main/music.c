/* modules/al_main/music.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/music.c"

#include "src/smoke/smoke.h"

TEST(alife_trumpet_runs)
{
    smoke_boot();
    alife_trumpet(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_drum_runs)
{
    smoke_boot();
    alife_drum(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_sing_runs)
{
    smoke_boot();
    alife_sing(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
