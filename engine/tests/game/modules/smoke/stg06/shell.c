/* modules/stg06/shell.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/shell.c"

#include "src/smoke/smoke.h"

TEST(sky_deck_shell_fire_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sky_deck_shell_fire((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sky_deck_shell_fire_at_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sky_deck_shell_fire_at((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sky_deck_spot_draw_runs)
{
    smoke_boot();
    sky_deck_spot_draw((void *)&smoke_zeros, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}
