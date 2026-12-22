/* src/draw/light.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt):
 * light_stage_step */
#include "check.h"

#include "draw/light.c"

#include "src/smoke/smoke.h"

TEST(light_create_runs)
{
    smoke_boot();
    light_create(smoke_task(smoke_idle), (void *)&smoke_zeros,
                 (void *)&smoke_zeros);
    smoke_frames(60);
}
