/* modules/minicart/lap.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/lap.c"

#include "src/smoke/smoke.h"

TEST(lap_draw_runs)
{
    smoke_boot();
    lap_draw(0);
    smoke_frames(60);
}
