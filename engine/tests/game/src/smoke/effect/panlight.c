/* src/effect/panlight.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/panlight.c"

#include "src/smoke/smoke.h"

TEST(panlight_create_runs)
{
    smoke_boot();
    panlight_create((void *)&smoke_zeros);
    smoke_frames(60);
}
