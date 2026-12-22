/* src/effect/lens.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): lens_draw,
 * lens_create */
#include "check.h"

#include "effect/lens.c"

#include "src/smoke/smoke.h"

TEST(lens_draw_facing_runs)
{
    smoke_boot();
    lens_draw_facing((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
