/* modules/stg12/missile.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): e105_missile_release */
#include "check.h"

#include "stg12/missile.c"

#include "src/smoke/smoke.h"

TEST(e105_missile_create_runs)
{
    smoke_boot();
    e105_missile_create((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
