/* modules/advertise/buttons.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/buttons.c"

#include "src/smoke/smoke.h"

TEST(pad_choose_pressed_runs)
{
    smoke_boot();
    pad_choose_pressed();
    smoke_frames(60);
}

TEST(pad_back_pressed_runs)
{
    smoke_boot();
    pad_back_pressed();
    smoke_frames(60);
}
