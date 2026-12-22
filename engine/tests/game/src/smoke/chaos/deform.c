/* src/chaos/deform.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): deform_free */
#include "check.h"

#include "chaos/deform.c"

#include "src/smoke/smoke.h"

TEST(deform_step_runs)
{
    smoke_boot();
    deform_step((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(deform_create_runs)
{
    smoke_boot();
    deform_create((void *)&smoke_zeros, smoke_task(smoke_idle)->work);
    smoke_frames(60);
}

TEST(fun_8c0fce40_runs)
{
    smoke_boot();
    fun_8c0fce40((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(deform_use_moved_runs)
{
    smoke_boot();
    deform_use_moved((void *)&smoke_zeros);
    smoke_frames(60);
}
