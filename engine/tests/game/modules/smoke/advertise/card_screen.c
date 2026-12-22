/* modules/advertise/card_screen.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/card_screen.c"

#include "src/smoke/smoke.h"

TEST(card_screen_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    card_screen_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(card_screen_destroy_runs)
{
    smoke_boot();
    card_screen_destroy();
    smoke_frames(60);
}

TEST(card_screen_next_mode_runs)
{
    fault_zeros = 1;
    smoke_boot();
    card_screen_next_mode();
    smoke_frames(60);
}
