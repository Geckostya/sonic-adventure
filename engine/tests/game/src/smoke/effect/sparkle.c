/* src/effect/sparkle.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt):
 * sparkle_create_glint */
#include "check.h"

#include "effect/sparkle.c"

#include "src/smoke/smoke.h"

TEST(sparkle_create_runs)
{
    smoke_boot();
    sparkle_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 0);
    smoke_frames(60);
}
