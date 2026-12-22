/* src/draw/motion.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): motion_step */
#include "check.h"

#include "draw/motion.c"

#include "src/smoke/smoke.h"

TEST(motion_create_runs)
{
    smoke_boot();
    motion_create(smoke_task(smoke_idle)->work, 0);
    smoke_frames(60);
}

TEST(motion_weld_runs)
{
    smoke_boot();
    motion_weld(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
