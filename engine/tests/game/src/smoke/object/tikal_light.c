/* src/object/tikal_light.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/tikal_light.c"

#include "src/smoke/smoke.h"

TEST(tikal_light_create_runs)
{
    smoke_boot();
    tikal_light_create(smoke_task(smoke_idle), (void *)&smoke_zeros,
                       (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(tikal_light_set_runs)
{
    smoke_boot();
    tikal_light_set(smoke_task(smoke_idle), 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(tikal_light_flash_runs)
{
    smoke_run(tikal_light_flash, 60);
}

TEST(tikal_light_move_toward_runs)
{
    smoke_boot();
    tikal_light_move_toward((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
