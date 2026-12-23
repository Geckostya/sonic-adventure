/* src/draw/quad.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "draw/quad.c"

#include "src/smoke/smoke.h"

TEST(quad_draw_runs)
{
    fault_zeros = 1;
    smoke_boot();
    quad_draw((void *)&smoke_zeros);
    smoke_frames(60);
}
