/* modules/advertise/back.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/back.c"

#include "src/smoke/smoke.h"

TEST(back_draw_runs)
{
    smoke_boot();
    back_draw(1.0F);
    smoke_frames(60);
}
