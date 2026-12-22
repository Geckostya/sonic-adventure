/* src/effect/dust.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt):
 * dust_rise_step, dust_step */
#include "check.h"

#include "effect/dust.c"

#include "src/smoke/smoke.h"

TEST(dust_create_runs)
{
    smoke_boot();
    dust_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(dust_create_from_runs)
{
    smoke_boot();
    dust_create_from((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(dust_create_glow_runs)
{
    smoke_boot();
    dust_create_glow((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(dust_grow_step_runs)
{
    smoke_boot();
    dust_grow_step((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
