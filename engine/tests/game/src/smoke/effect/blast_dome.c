/* src/effect/blast_dome.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt):
 * blast_dome_set_alpha */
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

TEST(blast_dome_draw_runs)
{
    smoke_boot();
    blast_dome_draw();
    smoke_frames(60);
}
