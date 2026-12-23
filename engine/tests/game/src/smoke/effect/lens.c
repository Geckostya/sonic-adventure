/* src/effect/lens.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/lens.c"

#include "src/smoke/smoke.h"

TEST(lens_draw_runs)
{
    fault_zeros = 1;
    smoke_boot();
    lens_ghosts[10].texture = GHOST_END;
    lens_draw((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(lens_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    lens_ghosts[10].texture = GHOST_END;
    lens_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(lens_draw_facing_runs)
{
    smoke_boot();
    lens_draw_facing((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
