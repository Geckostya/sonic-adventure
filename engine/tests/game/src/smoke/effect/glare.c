/* src/effect/glare.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/glare.c"

#include "src/smoke/smoke.h"

TEST(glare_draw_runs)
{
    smoke_boot();
    glare_draw((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F,
               (void *)&smoke_zeros);
    smoke_frames(60);
}
