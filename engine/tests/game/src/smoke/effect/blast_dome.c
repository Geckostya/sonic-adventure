/* src/effect/blast_dome.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/blast_dome.c"

#include "src/smoke/smoke.h"

TEST(blast_dome_init_runs)
{
    smoke_boot();
    blast_dome_init();
    smoke_frames(60);
}

TEST(blast_dome_scroll_runs)
{
    smoke_boot();
    blast_dome_scroll(0);
    smoke_frames(60);
}

TEST(blast_dome_blend_runs)
{
    smoke_boot();
    blast_dome_blend(1.0F);
    smoke_frames(60);
}

TEST(blast_dome_set_alpha_runs)
{
    fault_zeros = 1;
    smoke_boot();
    blast_dome_set_alpha(1.0F);
    smoke_frames(60);
}

TEST(blast_dome_draw_runs)
{
    smoke_boot();
    blast_dome_draw();
    smoke_frames(60);
}
