/* src/draw/action.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): draw_action */
#include "check.h"

#include "draw/action.c"

#include "src/smoke/smoke.h"

TEST(draw_motion_runs)
{
    smoke_boot();
    draw_motion((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(draw_shape_motion_runs)
{
    smoke_boot();
    draw_shape_motion((void *)&smoke_zeros, (void *)&smoke_zeros,
                      (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
