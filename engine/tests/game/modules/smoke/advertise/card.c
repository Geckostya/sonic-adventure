/* modules/advertise/card.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/card.c"

#include "src/smoke/smoke.h"

TEST(card_open_runs)
{
    fault_zeros = 1;
    smoke_boot();
    card_open();
    smoke_frames(60);
}

TEST(card_close_runs)
{
    smoke_boot();
    card_close();
    smoke_frames(60);
}

TEST(card_pick_summary_runs)
{
    smoke_boot();
    card_pick_summary();
    smoke_frames(60);
}
