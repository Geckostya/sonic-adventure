/* modules/al_main/icon.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/icon.c"

#include "src/smoke/smoke.h"

TEST(alife_icon_clear_runs)
{
    smoke_boot();
    alife_icon_clear(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_icon_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_icon_step(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_icon_draw_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_icon_draw(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
